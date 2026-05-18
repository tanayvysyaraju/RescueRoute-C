#include "../include/engine.h"
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>

// Simple metrics collector used by engine.c
typedef struct Metrics {
    double* response_times;
    int capacity;
    int count;
    pthread_mutex_t lock;
} Metrics;

static Metrics metrics = {0};

void metrics_init(int cap) {
    metrics.response_times = malloc(sizeof(double) * cap);
    metrics.capacity = cap;
    metrics.count = 0;
    pthread_mutex_init(&metrics.lock, NULL);
}

void metrics_record_response(double v) {
    pthread_mutex_lock(&metrics.lock);
    if (metrics.count >= metrics.capacity) {
        int newcap = metrics.capacity * 2;
        metrics.response_times = realloc(metrics.response_times, sizeof(double) * newcap);
        metrics.capacity = newcap;
    }
    metrics.response_times[metrics.count++] = v;
    pthread_mutex_unlock(&metrics.lock);
}

static int cmpd(const void* a, const void* b) {
    double da = *(const double*)a;
    double db = *(const double*)b;
    if (da < db) return -1; if (da > db) return 1; return 0;
}

void metrics_report() {
    pthread_mutex_lock(&metrics.lock);
    int n = metrics.count;
    if (n == 0) {
        printf("Metrics: no responses recorded yet\n");
        pthread_mutex_unlock(&metrics.lock);
        return;
    }
    double sum = 0;
    for (int i = 0; i < n; ++i) sum += metrics.response_times[i];
    double avg = sum / n;
    double* copy = malloc(sizeof(double) * n);
    memcpy(copy, metrics.response_times, sizeof(double) * n);
    qsort(copy, n, sizeof(double), cmpd);
    double p95 = copy[(int)(0.95 * (n-1))];
    printf("Metrics: count=%d avg=%.3f p95=%.3f\n", n, avg, p95);
    free(copy);
    pthread_mutex_unlock(&metrics.lock);
}

void metrics_free_all() {
    pthread_mutex_destroy(&metrics.lock);
    free(metrics.response_times);
}

void metrics_write_csv(const char* path) {
    pthread_mutex_lock(&metrics.lock);
    FILE* f = fopen(path, "w");
    if (!f) { pthread_mutex_unlock(&metrics.lock); return; }
    fprintf(f, "response_time\n");
    for (int i = 0; i < metrics.count; ++i) fprintf(f, "%.6f\n", metrics.response_times[i]);
    // summary
    double sum = 0;
    for (int i = 0; i < metrics.count; ++i) sum += metrics.response_times[i];
    double avg = metrics.count ? sum / metrics.count : 0;
    qsort(metrics.response_times, metrics.count, sizeof(double), cmpd);
    double p95 = metrics.count ? metrics.response_times[(int)(0.95 * (metrics.count - 1))] : 0;
    fprintf(f, "\ncount,avg,p95\n%d,%.6f,%.6f\n", metrics.count, avg, p95);
    fclose(f);
    pthread_mutex_unlock(&metrics.lock);
}
