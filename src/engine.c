#include "../include/engine.h"
#include "../include/dijkstra.h"
#include "../include/metrics.h"
#include "../include/route_cache.h"
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

// Incident queue (simple linked list)
typedef struct IncNode { Incident inc; struct IncNode* next; } IncNode;

static IncNode* inc_head = NULL;
static IncNode* inc_tail = NULL;
static pthread_mutex_t inc_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t inc_cond = PTHREAD_COND_INITIALIZER;

static Ambulance* ambulances = NULL;
static int ambulance_count = 0;
static Graph* global_graph = NULL;
static int sim_tick_ms = 100; // ms per tick
static int global_duration = 0;
// demand heatmap
static int* demand_count = NULL;
static pthread_mutex_t demand_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t ambulance_lock = PTHREAD_MUTEX_INITIALIZER;
static int stop_flag = 0;

static long current_tick() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec * 1000L + ts.tv_nsec/1000000L;
}

static void push_incident(Incident inc) {
    IncNode* n = malloc(sizeof(IncNode));
    n->inc = inc; n->next = NULL;
    pthread_mutex_lock(&inc_lock);
    if (inc_tail) inc_tail->next = n; else inc_head = n;
    inc_tail = n;
    pthread_cond_signal(&inc_cond);
    pthread_mutex_unlock(&inc_lock);
}

static int pop_incident(Incident* out) {
    pthread_mutex_lock(&inc_lock);
    while (!inc_head && !stop_flag) {
        pthread_cond_wait(&inc_cond, &inc_lock);
    }
    if (!inc_head && stop_flag) {
        pthread_mutex_unlock(&inc_lock);
        return 0;
    }
    IncNode* n = inc_head;
    inc_head = n->next;
    if (!inc_head) inc_tail = NULL;
    *out = n->inc;
    free(n);
    pthread_mutex_unlock(&inc_lock);
    return 1;
}

static void* incident_generator(void* arg) {
    int total_incidents = (intptr_t)arg;
    int created = 0;
    unsigned seed = time(NULL);
    while (created < total_incidents) {
        pthread_mutex_lock(&inc_lock);
        int stop = stop_flag;
        pthread_mutex_unlock(&inc_lock);
        if (stop) break;
        Incident inc;
        inc.id = created;
        inc.node = rand_r(&seed) % global_graph->n;
        inc.severity = 1 + (rand_r(&seed) % 5);
        inc.created_tick = current_tick();
        inc.assigned_ambulance = -1;
        pthread_mutex_lock(&demand_lock);
        if (demand_count) demand_count[inc.node]++;
        pthread_mutex_unlock(&demand_lock);
        push_incident(inc);
        created++;
        usleep(sim_tick_ms * (10 + (rand_r(&seed) % 41)));
    }
    return NULL;
}

static void* traffic_thread(void* arg) {
    unsigned seed = time(NULL) ^ 0xA5A5A5;
    Graph* g = global_graph;
    while (1) {
        pthread_mutex_lock(&inc_lock);
        if (stop_flag) {
            pthread_mutex_unlock(&inc_lock);
            break;
        }
        pthread_mutex_unlock(&inc_lock);
        // random pick edges and modify weight slightly
        int u = rand_r(&seed) % g->n;
        pthread_mutex_lock(&inc_lock); // reuse inc_lock to protect graph updates
        Edge* e = g->adj[u];
        int count = 0;
        for (Edge* t = e; t; t = t->next) count++;
        if (count > 0) {
            int sel = rand_r(&seed) % count;
            Edge* t = e;
            for (int i = 0; i < sel; ++i) t = t->next;
            double factor = 0.5 + (rand_r(&seed) % 150) / 100.0; // 0.5 .. 2.0
            t->weight *= factor;
            if (t->weight < 1.0) t->weight = 1.0;
            if (t->weight > 200.0) t->weight = 200.0;
        }
        route_cache_invalidate_all();
        pthread_mutex_unlock(&inc_lock);
        usleep(sim_tick_ms * 50); // slow changes
    }
    return NULL;
}

static void* rebalancer_thread(void* arg) {
    (void)arg;
    int cycle = 0;
    while (1) {
        // check for stop every 100ms while waiting for the next rebalance interval
        for (int i = 0; i < 50; ++i) {
            pthread_mutex_lock(&inc_lock);
            int stop = stop_flag;
            pthread_mutex_unlock(&inc_lock);
            if (stop) return NULL;
            usleep(100 * 1000);
        }
        int top = -1;
        int topv = 0;
        pthread_mutex_lock(&demand_lock);
        if (demand_count) {
            for (int i = 0; i < global_graph->n; ++i) {
                if (demand_count[i] > topv) { topv = demand_count[i]; top = i; }
            }
            if (topv > 0) {
                pthread_mutex_lock(&ambulance_lock);
                for (int i = 0; i < ambulance_count; ++i) {
                    if (!ambulances[i].busy) ambulances[i].node = top;
                }
                pthread_mutex_unlock(&ambulance_lock);
                for (int i = 0; i < global_graph->n; ++i) if (demand_count[i] > 0) demand_count[i]--;
            }
        }
        pthread_mutex_unlock(&demand_lock);
    }
    return NULL;
}

static void* dispatcher_thread(void* arg) {
    (void)arg;
    while (1) {
        Incident inc;
        if (!pop_incident(&inc)) break;
        int best_a = -1;
        double best_score = 1e18;
        int* parents = malloc(sizeof(int) * global_graph->n);
        for (int i = 0; i < ambulance_count; ++i) {
            pthread_mutex_lock(&ambulance_lock);
            int busy = ambulances[i].busy;
            int node = ambulances[i].node;
            pthread_mutex_unlock(&ambulance_lock);
            if (busy) continue;
            Route rtmp;
            double eta = 1e18;
            if (route_cache_get(node, inc.node, &rtmp)) {
                eta = rtmp.dist;
            } else {
                double* dist = dijkstra(global_graph, node, inc.node, parents);
                eta = dist[inc.node];
                int cur = inc.node;
                int pathlen = 0;
                int* pathbuf = malloc(sizeof(int) * global_graph->n);
                while (cur >= 0 && cur != node && pathlen < global_graph->n) {
                    pathbuf[pathlen++] = cur;
                    cur = parents[cur];
                }
                if (cur == node) {
                    pathbuf[pathlen++] = node;
                    int* nodes = malloc(sizeof(int) * pathlen);
                    for (int k = 0; k < pathlen; ++k) nodes[k] = pathbuf[pathlen-1-k];
                    Route r;
                    r.src = node; r.dst = inc.node; r.len = pathlen; r.dist = eta; r.nodes = nodes;
                    route_cache_put(&r);
                    free(nodes);
                }
                free(pathbuf);
                free(dist);
            }
            double score = eta - (inc.severity * 2.0);
            if (score < best_score) { best_score = score; best_a = i; }
        }
        free(parents);
        if (best_a == -1) {
            inc.created_tick += sim_tick_ms;
            push_incident(inc);
            continue;
        }
        pthread_mutex_lock(&ambulance_lock);
        ambulances[best_a].busy = 1;
        ambulances[best_a].available_tick = current_tick();
        int amb_node = ambulances[best_a].node;
        pthread_mutex_unlock(&ambulance_lock);
        Route r2;
        double travel_time;
        if (route_cache_get(amb_node, inc.node, &r2)) {
            travel_time = r2.dist;
        } else {
            int* parents2 = malloc(sizeof(int) * global_graph->n);
            double* dist2 = dijkstra(global_graph, amb_node, inc.node, parents2);
            travel_time = dist2[inc.node];
            int cur = inc.node;
            int pathlen = 0;
            int* pathbuf = malloc(sizeof(int) * global_graph->n);
            while (cur >= 0 && cur != amb_node && pathlen < global_graph->n) {
                pathbuf[pathlen++] = cur;
                cur = parents2[cur];
            }
            if (cur == amb_node) {
                pathbuf[pathlen++] = amb_node;
                int* nodes = malloc(sizeof(int) * pathlen);
                for (int k = 0; k < pathlen; ++k) nodes[k] = pathbuf[pathlen-1-k];
                Route r;
                r.src = amb_node; r.dst = inc.node; r.len = pathlen; r.dist = travel_time; r.nodes = nodes;
                route_cache_put(&r);
                free(nodes);
            }
            free(pathbuf);
            free(dist2);
            free(parents2);
        }
        long sleep_ms = (long)(travel_time * sim_tick_ms);
        if (sleep_ms < 1) sleep_ms = sim_tick_ms;
        usleep(sleep_ms * 1000);
        double response_min = travel_time;
        metrics_record_response(response_min);
        pthread_mutex_lock(&ambulance_lock);
        ambulances[best_a].node = inc.node;
        ambulances[best_a].busy = 0;
        pthread_mutex_unlock(&ambulance_lock);
        usleep(1000);
    }
    return NULL;
}

void engine_run(Graph* g, int n_ambulances, int duration_ticks, int tick_ms, int total_incidents) {
    global_graph = g;
    sim_tick_ms = tick_ms;
    ambulance_count = n_ambulances;
    ambulances = calloc(n_ambulances, sizeof(Ambulance));
    for (int i = 0; i < n_ambulances; ++i) {
        ambulances[i].id = i;
        ambulances[i].node = i % g->n;
        ambulances[i].busy = 0;
        ambulances[i].available_tick = 0;
    }
    metrics_init(1024);
    // init route cache and demand heatmap
    route_cache_init(1024);
    demand_count = calloc(g->n, sizeof(int));

    pthread_t tg, td, tt, tr;
    pthread_create(&tg, NULL, incident_generator, (void*)(intptr_t)total_incidents);
    pthread_create(&td, NULL, dispatcher_thread, NULL);
    pthread_create(&tt, NULL, traffic_thread, NULL);
    pthread_create(&tr, NULL, rebalancer_thread, NULL);

    int ticks_to_run = duration_ticks;
    for (int t = 0; t < ticks_to_run; ++t) {
        usleep(tick_ms * 1000);
        if (t % 5 == 0) {
            metrics_report();
        }
    }

    pthread_mutex_lock(&inc_lock);
    stop_flag = 1;
    pthread_cond_broadcast(&inc_cond);
    pthread_mutex_unlock(&inc_lock);

    pthread_join(tg, NULL);
    pthread_join(td, NULL);
    pthread_join(tt, NULL);
    pthread_join(tr, NULL);

    metrics_report();
    system("mkdir -p logs");
    metrics_write_csv("logs/metrics.csv");
    metrics_free_all();
    route_cache_free();
    free(demand_count);
    free(ambulances);
}

