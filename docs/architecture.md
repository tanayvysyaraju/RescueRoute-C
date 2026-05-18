RescueRoute-C Architecture
==========================

High-level components:

- Graph core: adjacency list in `include/graph.h` + `src/graph.c`.
- Custom min-heap: `include/heap.h` + `src/heap.c`.
- Dijkstra routing: `src/dijkstra.c`.
- Engine: incident generator, dispatcher, traffic, simulation loop in `src/engine.c`.
- Metrics: simple collector in `src/metrics.c`.

Build with `make` and run `bin/rescue_route`.
