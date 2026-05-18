#include "../include/dijkstra.h"
#include "../include/heap.h"
#include <stdlib.h>
#include <float.h>

double* dijkstra(Graph* g, int src, int dst, int* parents_out) {
    int n = g->n;
    double* dist = malloc(sizeof(double) * n);
    int* parent = malloc(sizeof(int) * n);
    for (int i = 0; i < n; ++i) { dist[i] = 1e18; parent[i] = -1; }
    MinHeap* h = heap_create(n*2 + 16);
    dist[src] = 0;
    heap_push(h, src, 0.0);
    while (!heap_empty(h)) {
        HeapItem it = heap_pop(h);
        int u = it.node;
        double d = it.key;
        if (d > dist[u]) continue;
        if (u == dst) break;
        for (Edge* e = g->adj[u]; e; e = e->next) {
            int v = e->to;
            double nd = d + e->weight;
            if (nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                heap_push(h, v, nd);
            }
        }
    }
    heap_free(h);
    if (parents_out) {
        for (int i = 0; i < n; ++i) parents_out[i] = parent[i];
    }
    free(parent);
    return dist;
}
