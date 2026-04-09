#ifndef SESSION_MEMORY_H
#define SESSION_MEMORY_H

#include <stdbool.h>
#include <stddef.h>

#define SESSION_MEMORY_MAX_PATH 512
#define SESSION_MEMORY_MAX_CONTENT 65536

typedef struct {
    int minimum_message_tokens_to_init;
    int minimum_tokens_between_update;
    int tool_calls_between_updates;
} session_memory_config_t;

typedef struct {
    bool success;
    char memory_path[SESSION_MEMORY_MAX_PATH];
    char *error;
} manual_extraction_result_t;

void session_memory_init(void);
bool session_memory_should_extract(const char *messages_json, int message_count, int current_token_count);
manual_extraction_result_t session_memory_manual_extract(const char *messages_json, int message_count);

session_memory_config_t session_memory_get_config(void);
void session_memory_set_config(const session_memory_config_t *config);

bool session_memory_is_initialized(void);
void session_memory_mark_initialized(void);

int session_memory_get_tool_calls_between_updates(void);
bool session_memory_has_met_initialization_threshold(int current_token_count);
bool session_memory_has_met_update_threshold(int current_token_count);

void session_memory_mark_extraction_started(void);
void session_memory_mark_extraction_completed(void);
void session_memory_record_extraction_token_count(int token_count);

const char *session_memory_get_last_summarized_message_id(void);
void session_memory_set_last_summarized_message_id(const char *message_id);

char *session_memory_get_content(void);
bool session_memory_save_content(const char *content);

char *session_memory_build_update_prompt(const char *current_notes, const char *notes_path);

void session_memory_reset_state(void);

#endif