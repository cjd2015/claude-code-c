#ifndef CCODE_LOG_H
#define CCODE_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define MAX_IN_MEMORY_ERRORS 100
#define MAX_ERROR_MESSAGE_LEN 1024

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR
} log_level_t;

typedef struct {
    char error[MAX_ERROR_MESSAGE_LEN];
    char timestamp[64];
} in_memory_error_t;

typedef struct LogOption LogOption;
struct LogOption {
    char *date;
    char *full_path;
    char *first_prompt;
    int message_count;
    time_t created;
    time_t modified;
    bool is_sidechain;
    char *session_id;
    char *summary;
    char *custom_title;
    char *agent_name;
};

typedef struct {
    void (*log_error)(const char *message);
    void (*log_mcp_error)(const char *server_name, const char *error);
    void (*log_mcp_debug)(const char *server_name, const char *message);
    char *(*get_errors_path)(void);
    char *(*get_mcp_logs_path)(const char *server_name);
} log_sink_t;

void log_init(log_level_t level);
void log_set_level(log_level_t level);
log_level_t log_get_level(void);

void log_debug(const char *format, ...);
void log_info(const char *format, ...);
void log_warn(const char *format, ...);
void log_error_msg(const char *format, ...);

void log_error(const char *error);
void log_mcp_error(const char *server_name, const char *error);
void log_mcp_debug(const char *server_name, const char *message);

void attach_log_sink(log_sink_t *sink);
void detach_log_sink(void);

in_memory_error_t *get_in_memory_errors(int *count);
void clear_in_memory_errors(void);
void reset_error_log_for_testing(void);

char *date_to_filename(const char *date_str);
char *format_timestamp(time_t timestamp);

int load_error_logs(const char *path, LogOption **logs_out);
void free_log_options(LogOption *logs, int count);

#endif
