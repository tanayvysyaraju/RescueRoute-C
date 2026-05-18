#ifndef HEAP_H
#define HEAP_H

typedef struct HeapItem { int node; double key; } HeapItem;

typedef struct MinHeap {
    HeapItem* data;
    int size;
    int capacity;
} MinHeap;

MinHeap* heap_create(int capacity);
void heap_free(MinHeap* h);
void heap_push(MinHeap* h, int node, double key);
HeapItem heap_pop(MinHeap* h);
int heap_empty(MinHeap* h);
void heap_decrease_key(MinHeap* h, int node, double newkey);

#endif
