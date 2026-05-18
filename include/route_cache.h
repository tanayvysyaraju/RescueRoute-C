#ifndef ROUTE_CACHE_H
#define ROUTE_CACHE_H

#include <stddef.h>

typedef struct Route {
    int src;
    int dst;
    int* nodes; // path nodes
    int len;
    double dist;
} Route;

// initialize cache with capacity
void route_cache_init(int capacity);
// free cache
void route_cache_free();
// lookup returns 1 and fills *out if found, 0 otherwise (caller must not free out->nodes)
int route_cache_get(int src, int dst, Route* out);
// insert route (copies nodes)
void route_cache_put(const Route* r);
// invalidate all entries (called on traffic updates)
void route_cache_invalidate_all();

#endif
