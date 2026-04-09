#ifndef API_ERRORS_H
#define API_ERRORS_H

#include <stdbool.h>

#define MAX_ERROR_MESSAGE_LEN 512

typedef enum {
    API_ERR_CATEGORY_NONE = 0,
    API_ERR_CATEGORY_AUTH,
    API_ERR_CATEGORY_RATE_LIMIT,
    API_ERR_CATEGORY_PROMPT_TOO_LONG,
    API_ERR_CATEGORY_MEDIA_SIZE,
    API_ERR_CATEGORY_SERVER_OVERLOAD,
    API_ERR_CATEGORY_INVALID_REQUEST,
    API_ERR_CATEGORY_CONNECTION,
    API_ERR_CATEGORY_TIMEOUT,
    API_ERR_CATEGORY_UNKNOWN
} api_error_category_t;

typedef struct {
    api_error_category_t category;
    int status_code;
    char message[MAX_ERROR_MESSAGE_LEN];
    char details[MAX_ERROR_MESSAGE_LEN];
    bool retryable;
} api_error_info_t;

api_error_category_t api_error_classify(int status_code, const char *message);
const char *api_error_category_string(api_error_category_t category);
const char *api_error_get_user_message(api_error_category_t category, bool is_interactive);
bool api_error_is_retryable(api_error_category_t category, int status_code);

int api_error_parse_response(const char *json_body, api_error_info_t *error_info);
const char *api_error_format(const api_error_info_t *error_info, char *buffer, size_t buffer_size);

typedef enum {
    API_RATE_LIMIT_TYPE_UNKNOWN,
    API_RATE_LIMIT_TYPE_FIVE_HOUR,
    API_RATE_LIMIT_TYPE_SEVEN_DAY,
    API_RATE_LIMIT_TYPE_SEVEN_DAY_OPUS,
    API_RATE_LIMIT_TYPE_OVERAGE
} api_rate_limit_type_t;

typedef struct {
    api_rate_limit_type_t type;
    int limit;
    int remaining;
    long long reset_at;
    bool is_overage;
    bool overage_allowed;
} api_rate_limit_info_t;

int api_error_parse_rate_limit_headers(
    const char *rate_limit_header,
    const char *reset_header,
    const char *overage_status_header,
    api_rate_limit_info_t *limit_info
);

const char *api_rate_limit_get_message(const api_rate_limit_info_t *limit_info);

#endif