#ifndef METRICS_H
#define METRICS_H

void metrics_init(int cap);
void metrics_record_response(double v);
void metrics_report();
void metrics_free_all();
// write raw response times and summary to CSV
void metrics_write_csv(const char* path);

#endif
