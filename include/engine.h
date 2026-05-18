#ifndef ENGINE_H
#define ENGINE_H

#include "graph.h"

typedef struct Incident {
    int id;
    int node;
    int severity; // 1..5
    long created_tick;
    int assigned_ambulance; // -1 if none
} Incident;

typedef struct Ambulance {
    int id;
    int node;
    int busy;
    long available_tick;
} Ambulance;

// start the simulation; blocks until duration expires
void engine_run(Graph* g, int n_ambulances, int duration_ticks, int tick_ms, int total_incidents);

#endif
