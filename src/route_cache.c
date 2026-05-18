#include "../include/route_cache.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

typedef struct Entry {
    struct Entry* prev;
    struct Entry* next;
    int used;
    Route route;
} Entry;

static Entry* entries = NULL;
static Entry* head = NULL; // most recent
static Entry* tail = NULL; // least recent
static int cap = 0;
static pthread_mutex_t cache_lock = PTHREAD_MUTEX_INITIALIZER;

void route_cache_init(int capacity) {
    pthread_mutex_lock(&cache_lock);
    if (capacity <= 0) capacity = 64;
    cap = capacity;
    entries = calloc(cap, sizeof(Entry));
    for (int i = 0; i < cap; ++i) entries[i].used = 0;
    head = tail = NULL;
    pthread_mutex_unlock(&cache_lock);
}

void route_cache_free() {
    pthread_mutex_lock(&cache_lock);
    if (!entries) { pthread_mutex_unlock(&cache_lock); return; }
    for (int i = 0; i < cap; ++i) if (entries[i].used) free(entries[i].route.nodes);
    free(entries);
    entries = NULL; head = tail = NULL; cap = 0;
    pthread_mutex_unlock(&cache_lock);
}

static void move_to_head(Entry* e) {
    if (e == head) return;
    // unlink
    if (e->prev) e->prev->next = e->next;
    if (e->next) e->next->prev = e->prev;
    if (e == tail) tail = e->prev;
    // insert at head
    e->prev = NULL;
    e->next = head;
    if (head) head->prev = e;
    head = e;
    if (!tail) tail = head;
}

int route_cache_get(int src, int dst, Route* out) {
    pthread_mutex_lock(&cache_lock);
    if (!entries) { pthread_mutex_unlock(&cache_lock); return 0; }
    for (int i = 0; i < cap; ++i) {
        if (!entries[i].used) continue;
        if (entries[i].route.src == src && entries[i].route.dst == dst) {
            move_to_head(&entries[i]);
            out->src = entries[i].route.src;
            out->dst = entries[i].route.dst;
            out->len = entries[i].route.len;
            out->dist = entries[i].route.dist;
            out->nodes = NULL;
            pthread_mutex_unlock(&cache_lock);
            return 1;
        }
    }
    pthread_mutex_unlock(&cache_lock);
    return 0;
}

void route_cache_put(const Route* r) {
    pthread_mutex_lock(&cache_lock);
    if (!entries) { pthread_mutex_unlock(&cache_lock); return; }
    // check if exists
    for (int i = 0; i < cap; ++i) {
        if (entries[i].used && entries[i].route.src == r->src && entries[i].route.dst == r->dst) {
            // replace
            free(entries[i].route.nodes);
            entries[i].route.len = r->len;
            entries[i].route.dist = r->dist;
            entries[i].route.nodes = malloc(sizeof(int) * r->len);
            memcpy(entries[i].route.nodes, r->nodes, sizeof(int) * r->len);
            move_to_head(&entries[i]);
            pthread_mutex_unlock(&cache_lock);
            return;
        }
    }
    // find free slot or evict tail
    Entry* slot = NULL;
    for (int i = 0; i < cap; ++i) if (!entries[i].used) { slot = &entries[i]; break; }
    if (!slot) {
        // evict tail
        slot = tail;
        if (!slot) { pthread_mutex_unlock(&cache_lock); return; }
        // remove tail
        if (slot->prev) slot->prev->next = NULL;
        tail = slot->prev;
        free(slot->route.nodes);
        slot->used = 0;
    }
    slot->used = 1;
    slot->route.src = r->src;
    slot->route.dst = r->dst;
    slot->route.len = r->len;
    slot->route.dist = r->dist;
    slot->route.nodes = malloc(sizeof(int) * r->len);
    memcpy(slot->route.nodes, r->nodes, sizeof(int) * r->len);
    // place at head
    slot->prev = NULL;
    slot->next = head;
    if (head) head->prev = slot;
    head = slot;
    if (!tail) tail = slot;
    pthread_mutex_unlock(&cache_lock);
}

void route_cache_invalidate_all() {
    pthread_mutex_lock(&cache_lock);
    if (!entries) { pthread_mutex_unlock(&cache_lock); return; }
    for (int i = 0; i < cap; ++i) {
        if (entries[i].used) {
            free(entries[i].route.nodes);
            entries[i].used = 0;
            entries[i].prev = entries[i].next = NULL;
        }
    }
    head = tail = NULL;
    pthread_mutex_unlock(&cache_lock);
}
