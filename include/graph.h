#ifndef GRAPH_H
#define GRAPH_H

#include <stddef.h>

typedef struct Edge {
    int to;
    double weight;
    struct Edge* next;
} Edge;

typedef struct Graph {
    int n;
    Edge** adj; // size n
} Graph;

Graph* graph_create(int n);
void graph_add_edge(Graph* g, int u, int v, double w);
void graph_free(Graph* g);

// utility: create random sparse graph
Graph* graph_random(int n, int avg_degree, unsigned seed);

#endif
