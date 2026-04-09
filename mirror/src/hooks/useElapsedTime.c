#include "useElapsedTime.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

static int64_t get_current_time_ms(void) {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    int64_t t = ((int64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return t / 10000;
}
#else
static int64_t get_current_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}
#endif

static int64_t compute_elapsed_ms(
    int64_t start_time_ms,
    bool is_running,
    int64_t paused_ms,
    int64_t end_time_ms) {
    int64_t now = is_running ? get_current_time_ms() : end_time_ms;
    int64_t elapsed = now - start_time_ms - paused_ms;
    return elapsed > 0 ? elapsed : 0;
}

static void format_duration_simple(int64_t total_ms, char *buffer, size_t size) {
    int64_t seconds = total_ms / 1000;
    int64_t minutes = seconds / 60;
    int64_t hours = minutes / 60;
    seconds = seconds % 60;
    minutes = minutes % 60;

    if (hours > 0) {
        snprintf(buffer, size, "%lldh %lldm", (long long)hours, (long long)minutes);
    } else if (minutes > 0) {
        snprintf(buffer, size, "%lldm %llds", (long long)minutes, (long long)seconds);
    } else {
        snprintf(buffer, size, "%llds", (long long)seconds);
    }
}

char *use_elapsed_time(
    int64_t start_time_ms,
    bool is_running,
    int64_t update_interval_ms,
    int64_t paused_ms,
    int64_t end_time_ms) {
    (void)update_interval_ms;

    int64_t elapsed = compute_elapsed_ms(start_time_ms, is_running, paused_ms, end_time_ms);

    char *result = malloc(32);
    if (!result) return NULL;

    format_duration_simple(elapsed, result, 32);
    return result;
}

void use_elapsed_time_free(char *str) {
    free(str);
}