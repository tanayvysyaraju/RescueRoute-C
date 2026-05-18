#include "../include/heap.h"
#include <stdlib.h>
#include <string.h>

static void swap(HeapItem* a, HeapItem* b) {
    HeapItem t = *a; *a = *b; *b = t;
}

MinHeap* heap_create(int capacity) {
    MinHeap* h = malloc(sizeof(MinHeap));
    h->capacity = capacity > 0 ? capacity : 128;
    h->data = malloc(sizeof(HeapItem) * h->capacity);
    h->size = 0;
    return h;
}

void heap_free(MinHeap* h) {
    if (!h) return;
    free(h->data);
    free(h);
}

static void heap_up(MinHeap* h, int idx) {
    while (idx > 0) {
        int p = (idx - 1) / 2;
        if (h->data[p].key <= h->data[idx].key) break;
        swap(&h->data[p], &h->data[idx]);
        idx = p;
    }
}

static void heap_down(MinHeap* h, int idx) {
    while (1) {
        int l = idx * 2 + 1;
        int r = l + 1;
        int smallest = idx;
        if (l < h->size && h->data[l].key < h->data[smallest].key) smallest = l;
        if (r < h->size && h->data[r].key < h->data[smallest].key) smallest = r;
        if (smallest == idx) break;
        swap(&h->data[smallest], &h->data[idx]);
        idx = smallest;
    }
}

void heap_push(MinHeap* h, int node, double key) {
    if (h->size >= h->capacity) {
        h->capacity *= 2;
        h->data = realloc(h->data, sizeof(HeapItem) * h->capacity);
    }
    h->data[h->size].node = node;
    h->data[h->size].key = key;
    heap_up(h, h->size);
    h->size++;
}

HeapItem heap_pop(MinHeap* h) {
    HeapItem it = { .node = -1, .key = 0 };
    if (h->size == 0) return it;
    it = h->data[0];
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        heap_down(h, 0);
    }
    return it;
}

int heap_empty(MinHeap* h) { return h->size == 0; }

// Note: This is O(n) decrease-key (we don't maintain index map for simplicity)
void heap_decrease_key(MinHeap* h, int node, double newkey) {
    for (int i = 0; i < h->size; ++i) {
        if (h->data[i].node == node) {
            if (newkey < h->data[i].key) {
                h->data[i].key = newkey;
                heap_up(h, i);
            }
            return;
        }
    }
    // if not found, push
    heap_push(h, node, newkey);
}
