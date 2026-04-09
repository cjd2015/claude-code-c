#ifndef SETTINGS_SYNC_TYPES_H
#define SETTINGS_SYNC_TYPES_H

#include <stdbool.h>
#include <stddef.h>

#define SETTINGS_SYNC_TIMEOUT_MS 10000
#define SETTINGS_SYNC_MAX_RETRIES 3
#define SETTINGS_SYNC_MAX_FILE_SIZE 512000

#define SYNC_KEY_USER_SETTINGS "~/.claude/settings.json"
#define SYNC_KEY_USER_MEMORY "~/.claude/CLAUDE.md"

typedef enum {
    SETTINGS_SYNC_SUCCESS,
    SETTINGS_SYNC_ERROR_NETWORK,
    SETTINGS_SYNC_ERROR_AUTH,
    SETTINGS_SYNC_ERROR_TIMEOUT,
    SETTINGS_SYNC_ERROR_INVALID_RESPONSE,
    SETTINGS_SYNC_ERROR_FILE_TOO_LARGE,
    SETTINGS_SYNC_ERROR_FILE_WRITE,
    SETTINGS_SYNC_ERROR_NO_DATA
} settings_sync_error_t;

typedef struct {
    char *user_id;
    int version;
    char *last_modified;
    char *checksum;
    char **entries_keys;
    char **entries_values;
    int entries_count;
} settings_sync_data_t;

typedef struct {
    bool success;
    settings_sync_data_t *data;
    bool is_empty;
    char *error;
    bool skip_retry;
} settings_sync_fetch_result_t;

typedef struct {
    bool success;
    char *checksum;
    char *last_modified;
    char *error;
} settings_sync_upload_result_t;

typedef struct {
    char *key;
    char *value;
} settings_sync_entry_t;

settings_sync_fetch_result_t *settings_sync_fetch_result_create(void);
void settings_sync_fetch_result_destroy(settings_sync_fetch_result_t *result);
settings_sync_upload_result_t *settings_sync_upload_result_create(void);
void settings_sync_upload_result_destroy(settings_sync_upload_result_t *result);
void settings_sync_data_destroy(settings_sync_data_t *data);

#endif