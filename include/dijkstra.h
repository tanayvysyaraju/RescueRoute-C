#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"

// returns distance array (size n) and fills parents (size n). Caller frees distance.
double* dijkstra(Graph* g, int src, int dst, int* parents_out);

#endif
