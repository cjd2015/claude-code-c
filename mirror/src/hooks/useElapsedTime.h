#ifndef USE_ELAPSED_TIME_H
#define USE_ELAPSED_TIME_H

#include <stdbool.h>
#include <stdint.h>

char *use_elapsed_time(
    int64_t start_time_ms,
    bool is_running,
    int64_t update_interval_ms,
    int64_t paused_ms,
    int64_t end_time_ms);

void use_elapsed_time_free(char *str);

#endif