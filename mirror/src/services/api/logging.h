#ifndef API_LOGGING_H
#define API_LOGGING_H

#include <stdbool.h>

typedef enum {
    API_LOG_LEVEL_DEBUG = 0,
    API_LOG_LEVEL_INFO,
    API_LOG_LEVEL_WARN,
    API_LOG_LEVEL_ERROR
} api_log_level_t;

typedef struct {
    int input_tokens;
    int output_tokens;
    int cached_input_tokens;
    int cache_creation_tokens;
    int duration_ms;
    int attempt;
    double cost_usd;
} api_usage_t;

typedef struct {
    char model[64];
    char provider[32];
    int message_count;
    int message_tokens;
    int status_code;
    const char *error;
    const char *error_type;
    int duration_ms;
    int attempt;
    const char *request_id;
    const char *gateway;
} api_log_event_t;

typedef void (*api_log_callback_t)(api_log_level_t level, const char *message, void *user_data);

void api_log_init(api_log_callback_t callback, void *user_data);
void api_log_set_level(api_log_level_t level);
void api_log_debug(const char *format, ...);
void api_log_info(const char *format, ...);
void api_log_warn(const char *format, ...);
void api_log_error(const char *format, ...);

void api_log_request(const char *model, const char *provider, int message_count);
void api_log_response(const api_log_event_t *event);
void api_log_error_response(const api_log_event_t *event);

void api_log_usage(const char *model, const api_usage_t *usage, const char *stop_reason);
void api_log_timing(const char *operation, int duration_ms);

typedef struct {
    char session_id[64];
    int api_call_count;
    int total_input_tokens;
    int total_output_tokens;
    double total_cost;
} api_session_stats_t;

void api_stats_init(api_session_stats_t *stats);
void api_stats_record_request(api_session_stats_t *stats, const api_usage_t *usage);
void api_stats_get_summary(const api_session_stats_t *stats, char *buffer, size_t buffer_size);

#endif