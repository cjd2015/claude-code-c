#include "services/api/logging.h"
#include "ccode/utils/stddefs.h"

static api_log_callback_t log_callback = NULL;
static void *log_user_data = NULL;
static api_log_level_t current_log_level = API_LOG_LEVEL_INFO;

void api_log_init(api_log_callback_t callback, void *user_data) {
    log_callback = callback;
    log_user_data = user_data;
}

void api_log_set_level(api_log_level_t level) {
    current_log_level = level;
}

static void log_message(api_log_level_t level, const char *message) {
    if (level < current_log_level) return;
    
    if (log_callback) {
        log_callback(level, message, log_user_data);
    } else {
        const char *level_str = "DEBUG";
        switch (level) {
            case API_LOG_LEVEL_DEBUG: level_str = "DEBUG"; break;
            case API_LOG_LEVEL_INFO: level_str = "INFO"; break;
            case API_LOG_LEVEL_WARN: level_str = "WARN"; break;
            case API_LOG_LEVEL_ERROR: level_str = "ERROR"; break;
        }
        
        time_t now = time(NULL);
        char time_str[32];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&now));
        
        printf("[%s] [%s] %s\n", time_str, level_str, message);
    }
}

void api_log_debug(const char *format, ...) {
    if (API_LOG_LEVEL_DEBUG < current_log_level) return;
    
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    log_message(API_LOG_LEVEL_DEBUG, buffer);
}

void api_log_info(const char *format, ...) {
    if (API_LOG_LEVEL_INFO < current_log_level) return;
    
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    log_message(API_LOG_LEVEL_INFO, buffer);
}

void api_log_warn(const char *format, ...) {
    if (API_LOG_LEVEL_WARN < current_log_level) return;
    
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    log_message(API_LOG_LEVEL_WARN, buffer);
}

void api_log_error(const char *format, ...) {
    if (API_LOG_LEVEL_ERROR < current_log_level) return;
    
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    log_message(API_LOG_LEVEL_ERROR, buffer);
}

void api_log_request(const char *model, const char *provider, int message_count) {
    api_log_info("API Request: model=%s provider=%s messages=%d",
        model ? model : "unknown",
        provider ? provider : "unknown",
        message_count);
}

void api_log_response(const api_log_event_t *event) {
    if (!event) return;
    
    api_log_info("API Response: model=%s status=%d duration=%dms attempt=%d",
        event->model,
        event->status_code,
        event->duration_ms,
        event->attempt);
    
    if (event->status_code > 0 && event->status_code < 200) {
        api_log_error("Unexpected status code: %d", event->status_code);
    }
}

void api_log_error_response(const api_log_event_t *event) {
    if (!event) return;
    
    api_log_error("API Error: model=%s status=%d error=%s type=%s duration=%dms attempt=%d",
        event->model,
        event->status_code,
        event->error ? event->error : "unknown",
        event->error_type ? event->error_type : "unknown",
        event->duration_ms,
        event->attempt);
    
    if (event->request_id) {
        api_log_error("Request ID: %s", event->request_id);
    }
    
    if (event->gateway) {
        api_log_error("Gateway: %s", event->gateway);
    }
}

void api_log_usage(const char *model, const api_usage_t *usage, const char *stop_reason) {
    if (!usage) return;
    
    api_log_info("API Usage: model=%s input=%d output=%d cached=%d cost=%.6f duration=%dms attempt=%d stop=%s",
        model ? model : "unknown",
        usage->input_tokens,
        usage->output_tokens,
        usage->cached_input_tokens,
        usage->cost_usd,
        usage->duration_ms,
        usage->attempt,
        stop_reason ? stop_reason : "unknown");
}

void api_log_timing(const char *operation, int duration_ms) {
    api_log_debug("Timing: %s took %dms", operation ? operation : "unknown", duration_ms);
}

void api_stats_init(api_session_stats_t *stats) {
    if (!stats) return;
    memset(stats, 0, sizeof(api_session_stats_t));
}

void api_stats_record_request(api_session_stats_t *stats, const api_usage_t *usage) {
    if (!stats || !usage) return;
    
    stats->api_call_count++;
    stats->total_input_tokens += usage->input_tokens;
    stats->total_output_tokens += usage->output_tokens;
    stats->total_cost += usage->cost_usd;
}

void api_stats_get_summary(const api_session_stats_t *stats, char *buffer, size_t buffer_size) {
    if (!stats || !buffer || buffer_size == 0) return;
    
    snprintf(buffer, buffer_size,
        "API Session Stats:\n"
        "  API Calls: %d\n"
        "  Input Tokens: %d\n"
        "  Output Tokens: %d\n"
        "  Total Cost: $%.6f",
        stats->api_call_count,
        stats->total_input_tokens,
        stats->total_output_tokens,
        stats->total_cost);
}