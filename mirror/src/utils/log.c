#include "utils/log.h"
#include "utils/fs.h"
#include "ccode/utils/stddefs.h"

static log_level_t global_log_level = LOG_LEVEL_INFO;
static log_sink_t *current_sink = NULL;

static in_memory_error_t in_memory_errors[MAX_IN_MEMORY_ERRORS];
static int in_memory_error_count = 0;

void log_init(log_level_t level) {
    global_log_level = level;
    in_memory_error_count = 0;
}

void log_set_level(log_level_t level) {
    global_log_level = level;
}

log_level_t log_get_level(void) {
    return global_log_level;
}

static void log_message(log_level_t level, const char *format, va_list args) {
    if (level < global_log_level) {
        return;
    }

    const char *prefix = "";
    switch (level) {
        case LOG_LEVEL_DEBUG: prefix = "[DEBUG] "; break;
        case LOG_LEVEL_INFO:  prefix = "[INFO] ";  break;
        case LOG_LEVEL_WARN:  prefix = "[WARN] ";  break;
        case LOG_LEVEL_ERROR: prefix = "[ERROR] "; break;
    }

    fprintf(stderr, "%s", prefix);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
}

void log_debug(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_message(LOG_LEVEL_DEBUG, format, args);
    va_end(args);
}

void log_info(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_message(LOG_LEVEL_INFO, format, args);
    va_end(args);
}

void log_warn(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_message(LOG_LEVEL_WARN, format, args);
    va_end(args);
}

void log_error_msg(const char *format, ...) {
    va_list args;
    va_start(args, format);
    log_message(LOG_LEVEL_ERROR, format, args);
    va_end(args);
}

static void add_to_in_memory_error_log(const char *error, const char *timestamp) {
    if (in_memory_error_count >= MAX_IN_MEMORY_ERRORS) {
        for (int i = 0; i < MAX_IN_MEMORY_ERRORS - 1; i++) {
            in_memory_errors[i] = in_memory_errors[i + 1];
        }
        in_memory_error_count--;
    }

    strncpy(in_memory_errors[in_memory_error_count].error, error, MAX_ERROR_MESSAGE_LEN - 1);
    in_memory_errors[in_memory_error_count].error[MAX_ERROR_MESSAGE_LEN - 1] = '\0';
    strncpy(in_memory_errors[in_memory_error_count].timestamp, timestamp, sizeof(in_memory_errors[0].timestamp) - 1);
    in_memory_errors[in_memory_error_count].timestamp[sizeof(in_memory_errors[0].timestamp) - 1] = '\0';
    in_memory_error_count++;
}

void log_error(const char *error) {
    if (!error) return;

    char timestamp[64];
    format_timestamp(time(NULL));

    add_to_in_memory_error_log(error, timestamp);

    if (current_sink && current_sink->log_error) {
        current_sink->log_error(error);
    }
}

void log_mcp_error(const char *server_name, const char *error) {
    if (!server_name || !error) return;

    if (current_sink && current_sink->log_mcp_error) {
        current_sink->log_mcp_error(server_name, error);
    }
}

void log_mcp_debug(const char *server_name, const char *message) {
    if (!server_name || !message) return;

    if (current_sink && current_sink->log_mcp_debug) {
        current_sink->log_mcp_debug(server_name, message);
    }
}

void attach_log_sink(log_sink_t *sink) {
    if (current_sink != NULL) {
        return;
    }
    current_sink = sink;
}

void detach_log_sink(void) {
    current_sink = NULL;
}

in_memory_error_t *get_in_memory_errors(int *count) {
    if (count) {
        *count = in_memory_error_count;
    }
    return in_memory_errors;
}

void clear_in_memory_errors(void) {
    in_memory_error_count = 0;
}

void reset_error_log_for_testing(void) {
    current_sink = NULL;
    in_memory_error_count = 0;
}

char *date_to_filename(const char *date_str) {
    static char buffer[64];
    if (!date_str) return "";

    int len = strlen(date_str);
    int out_idx = 0;

    for (int i = 0; i < len && out_idx < (int)sizeof(buffer) - 1; i++) {
        char c = date_str[i];
        if (c == ':' || c == '.') {
            buffer[out_idx++] = '-';
        } else {
            buffer[out_idx++] = c;
        }
    }
    buffer[out_idx] = '\0';
    return buffer;
}

char *format_timestamp(time_t timestamp) {
    static char buffer[64];
    struct tm *tm_info = localtime(&timestamp);
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", tm_info);
    return buffer;
}

int load_error_logs(const char *path, LogOption **logs_out) {
    if (!path || !logs_out) return -1;

    int file_count = 0;
    CCodeDirEntry *entries = ccode_read_dir(path, &file_count);
    if (!entries) {
        return -1;
    }

    LogOption *logs = calloc(file_count, sizeof(LogOption));
    if (!logs) {
        ccode_free_dir_entries(entries, file_count);
        return -1;
    }

    int valid_count = 0;
    for (int i = 0; i < file_count; i++) {
        if (!entries[i].is_file) continue;

        char *content = ccode_read_file(entries[i].name, NULL);
        if (!content) continue;

        logs[valid_count].full_path = strdup(entries[i].name);
        logs[valid_count].date = strdup("");
        logs[valid_count].first_prompt = strdup("No prompt");
        logs[valid_count].message_count = 0;
        logs[valid_count].is_sidechain = false;

        free(content);
        valid_count++;
    }

    ccode_free_dir_entries(entries, file_count);
    *logs_out = logs;
    return valid_count;
}

void free_log_options(LogOption *logs, int count) {
    if (!logs) return;

    for (int i = 0; i < count; i++) {
        free(logs[i].date);
        free(logs[i].full_path);
        free(logs[i].first_prompt);
        free(logs[i].session_id);
        free(logs[i].summary);
        free(logs[i].custom_title);
        free(logs[i].agent_name);
    }
    free(logs);
}
