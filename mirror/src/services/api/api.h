#ifndef API_H
#define API_H

#include <stdbool.h>
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define API_MAX_HEADERS 32
#define API_MAX_API_KEY_LEN 256
#define API_MAX_URL_LEN 512

typedef enum {
    API_ERROR_NONE = 0,
    API_ERROR_NETWORK,
    API_ERROR_AUTH,
    API_ERROR_RATE_LIMIT,
    API_ERROR_INVALID_REQUEST,
    API_ERROR_SERVER,
    API_ERROR_TIMEOUT,
    API_ERROR_JSON_PARSE,
    API_ERROR_UNKNOWN
} api_error_t;

typedef struct {
    char key[64];
    char value[256];
} api_header_t;

typedef struct {
    char api_key[API_MAX_API_KEY_LEN];
    char base_url[API_MAX_URL_LEN];
    char version[32];
    int timeout_ms;
    int max_retries;
    api_header_t custom_headers[API_MAX_HEADERS];
    int custom_header_count;
    bool debug;
} api_config_t;

typedef struct {
    int status_code;
    char *body;
    size_t body_size;
    char *request_id;
    char *error_type;
    char *error_message;
} api_response_t;

typedef struct api_client api_client_t;

api_client_t *api_client_create(void);
void api_client_destroy(api_client_t *client);
int api_client_init(api_client_t *client, const api_config_t *config);
int api_client_set_api_key(api_client_t *client, const char *api_key);
int api_client_set_base_url(api_client_t *client, const char *url);
int api_client_set_timeout(api_client_t *client, int timeout_ms);
int api_client_set_max_retries(api_client_t *client, int retries);
int api_client_add_header(api_client_t *client, const char *key, const char *value);
api_error_t api_client_get_last_error(api_client_t *client);
const char *api_client_error_string(api_error_t error);

int api_client_post(
    api_client_t *client,
    const char *endpoint,
    const char *json_body,
    api_response_t *response
);

int api_client_post_streaming(
    api_client_t *client,
    const char *endpoint,
    const char *json_body,
    void (*callback)(const char *chunk, size_t len, void *user_data),
    void *user_data
);

void api_response_free(api_response_t *response);

char *api_create_message_request(
    const char *model,
    const char *system_prompt,
    const char **messages,
    int message_count,
    const char *tools_json,
    int max_tokens,
    bool stream
);

char *api_parse_response_content(const char *json_response);
char *api_parse_response_error(const char *json_response);
int api_parse_usage(const char *json_response, int *input_tokens, int *output_tokens);

typedef struct {
    char *text;
    char *type;
    char *id;
    char *name;
    char *input;
} api_message_content_t;

typedef struct {
    char role[16];
    api_message_content_t *content;
    int content_count;
} api_message_t;

api_message_t *api_parse_message_array(const char *json, int *count);
void api_message_array_free(api_message_t *messages, int count);

#endif