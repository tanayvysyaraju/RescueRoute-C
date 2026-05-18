RescueRoute-C
================

Real-time emergency dispatch optimization engine in C.

Build:

    make

Run (example benchmark):

    ./bin/rescue_route --nodes 200 --ambulances 20 --incidents 1000 --duration 30

Key features:
- Custom adjacency-list graph
- Custom binary min-heap
- Dijkstra shortest paths
- Event-driven simulation with pthreads
- Simple traffic updates and metrics (avg, p95)

Files:
- `src/` implementation
- `include/` headers
