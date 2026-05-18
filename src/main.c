#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/graph.h"
#include "../include/engine.h"

int main(int argc, char** argv) {
    int nodes = 200;
    int ambulances = 20;
    int incidents = 1000;
    int duration = 30; // ticks
    int tick_ms = 100; // ms per simulation minute

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--nodes") == 0 && i+1 < argc) nodes = atoi(argv[++i]);
        else if (strcmp(argv[i], "--ambulances") == 0 && i+1 < argc) ambulances = atoi(argv[++i]);
        else if (strcmp(argv[i], "--incidents") == 0 && i+1 < argc) incidents = atoi(argv[++i]);
        else if (strcmp(argv[i], "--duration") == 0 && i+1 < argc) duration = atoi(argv[++i]);
        else if (strcmp(argv[i], "--tick-ms") == 0 && i+1 < argc) tick_ms = atoi(argv[++i]);
        else if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [--nodes N] [--ambulances A] [--incidents I] [--duration T] [--tick-ms M]\n", argv[0]);
            return 0;
        }
    }

    printf("RescueRoute-C: nodes=%d ambulances=%d incidents=%d duration=%d tick_ms=%d\n",
           nodes, ambulances, incidents, duration, tick_ms);

    Graph* g = graph_random(nodes, 3, 12345);

    engine_run(g, ambulances, duration, tick_ms, incidents);

    graph_free(g);
    return 0;
}
