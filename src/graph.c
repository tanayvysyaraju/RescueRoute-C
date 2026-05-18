#include "../include/graph.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

Graph* graph_create(int n) {
    Graph* g = malloc(sizeof(Graph));
    g->n = n;
    g->adj = calloc(n, sizeof(Edge*));
    return g;
}

void graph_add_edge(Graph* g, int u, int v, double w) {
    if (u < 0 || u >= g->n || v < 0 || v >= g->n) return;
    Edge* e = malloc(sizeof(Edge));
    e->to = v;
    e->weight = w;
    e->next = g->adj[u];
    g->adj[u] = e;
}

Graph* graph_random(int n, int avg_degree, unsigned seed) {
    srand(seed);
    Graph* g = graph_create(n);
    for (int u = 0; u < n; ++u) {
        int deg = avg_degree; // fixed
        for (int k = 0; k < deg; ++k) {
            int v = rand() % n;
            if (v == u) continue;
            double w = 1 + (rand() % 20); // 1..20 minutes
            graph_add_edge(g, u, v, w);
            // make undirected-ish by adding reverse with same weight
            graph_add_edge(g, v, u, w);
        }
    }
    return g;
}

void graph_free(Graph* g) {
    if (!g) return;
    for (int i = 0; i < g->n; ++i) {
        Edge* e = g->adj[i];
        while (e) {
            Edge* nxt = e->next;
            free(e);
            e = nxt;
        }
    }
    free(g->adj);
    free(g);
}
