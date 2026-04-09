#include "services/api/errors.h"
#include "ccode/utils/stddefs.h"

static const char *error_category_strings[] = {
    "None",
    "Authentication",
    "Rate Limit",
    "Prompt Too Long",
    "Media Size",
    "Server Overload",
    "Invalid Request",
    "Connection",
    "Timeout",
    "Unknown"
};

const char *api_error_category_string(api_error_category_t category) {
    if (category >= 0 && category < sizeof(error_category_strings)/sizeof(error_category_strings[0])) {
        return error_category_strings[category];
    }
    return "Unknown";
}

api_error_category_t api_error_classify(int status_code, const char *message) {
    if (status_code == 401 || status_code == 403) {
        if (message) {
            if (strstr(message, "x-api-key") || strstr(message, "invalid")) {
                return API_ERR_CATEGORY_AUTH;
            }
            if (strstr(message, "OAuth") || strstr(message, "revoked")) {
                return API_ERR_CATEGORY_AUTH;
            }
        }
        return API_ERR_CATEGORY_AUTH;
    }
    
    if (status_code == 429) {
        return API_ERR_CATEGORY_RATE_LIMIT;
    }
    
    if (status_code == 413) {
        return API_ERR_CATEGORY_INVALID_REQUEST;
    }
    
    if (status_code == 400 || status_code == 422) {
        if (message) {
            if (strstr(message, "prompt is too long") || strstr(message, "Prompt is too long")) {
                return API_ERR_CATEGORY_PROMPT_TOO_LONG;
            }
            if (strstr(message, "image exceeds") || strstr(message, "PDF pages")) {
                return API_ERR_CATEGORY_MEDIA_SIZE;
            }
            if (strstr(message, "tool_use") || strstr(message, "tool_result")) {
                return API_ERR_CATEGORY_INVALID_REQUEST;
            }
        }
        return API_ERR_CATEGORY_INVALID_REQUEST;
    }
    
    if (status_code == 529) {
        return API_ERR_CATEGORY_SERVER_OVERLOAD;
    }
    
    if (status_code >= 500) {
        return API_ERR_CATEGORY_SERVER_OVERLOAD;
    }
    
    if (status_code == 0) {
        if (message) {
            if (strstr(message, "timeout") || strstr(message, "timed out")) {
                return API_ERR_CATEGORY_TIMEOUT;
            }
            if (strstr(message, "connection") || strstr(message, "ETIMEDOUT")) {
                return API_ERR_CATEGORY_CONNECTION;
            }
        }
        return API_ERR_CATEGORY_CONNECTION;
    }
    
    return API_ERR_CATEGORY_UNKNOWN;
}

const char *api_error_get_user_message(api_error_category_t category, bool is_interactive) {
    switch (category) {
        case API_ERR_CATEGORY_AUTH:
            return is_interactive 
                ? "Authentication failed. Check your API key."
                : "Please run /login to authenticate.";
        
        case API_ERR_CATEGORY_RATE_LIMIT:
            return "Rate limit exceeded. Please wait and try again.";
        
        case API_ERR_CATEGORY_PROMPT_TOO_LONG:
            return "Prompt is too long. Try reducing the conversation context.";
        
        case API_ERR_CATEGORY_MEDIA_SIZE:
            return "File too large. Try a smaller file.";
        
        case API_ERR_CATEGORY_SERVER_OVERLOAD:
            return "Server overloaded. Please try again later.";
        
        case API_ERR_CATEGORY_INVALID_REQUEST:
            return "Invalid request. Check your input and try again.";
        
        case API_ERR_CATEGORY_CONNECTION:
            return "Unable to connect. Check your internet connection.";
        
        case API_ERR_CATEGORY_TIMEOUT:
            return "Request timed out. Try again.";
        
        default:
            return "An error occurred. Please try again.";
    }
}

bool api_error_is_retryable(api_error_category_t category, int status_code) {
    switch (category) {
        case API_ERR_CATEGORY_RATE_LIMIT:
        case API_ERR_CATEGORY_SERVER_OVERLOAD:
        case API_ERR_CATEGORY_TIMEOUT:
        case API_ERR_CATEGORY_CONNECTION:
            return true;
        
        case API_ERR_CATEGORY_INVALID_REQUEST:
            return false;
        
        case API_ERR_CATEGORY_AUTH:
        case API_ERR_CATEGORY_PROMPT_TOO_LONG:
        case API_ERR_CATEGORY_MEDIA_SIZE:
            return false;
        
        default:
            return status_code >= 500;
    }
}

static void trim_whitespace(char *str) {
    if (!str) return;
    
    char *end;
    while (isspace((unsigned char)*str)) str++;
    
    if (*str == 0) return;
    
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
}

static int json_extract_string(const char *json, const char *key, char *out, size_t out_size) {
    if (!json || !key || !out || out_size == 0) return -1;
    
    char search[128];
    snprintf(search, sizeof(search), "\"%s\"", key);
    
    const char *p = strstr(json, search);
    if (!p) return -1;
    
    p = strchr(p, ':');
    if (!p) return -1;
    p++;
    
    while (*p == ' ' || *p == '\t' || *p == '\n') p++;
    
    if (*p == '"') {
        p++;
        const char *end = strchr(p, '"');
        if (!end) return -1;
        size_t len = end - p;
        if (len >= out_size) len = out_size - 1;
        memcpy(out, p, len);
        out[len] = '\0';
        trim_whitespace(out);
        return 0;
    }
    
    return -1;
}

int api_error_parse_response(const char *json_body, api_error_info_t *error_info) {
    if (!json_body || !error_info) return -1;
    
    memset(error_info, 0, sizeof(api_error_info_t));
    
    const char *error_obj = strstr(json_body, "\"error\"");
    if (!error_obj) {
        error_info->category = API_ERR_CATEGORY_UNKNOWN;
        return 0;
    }
    
    const char *p = strchr(error_obj, '{');
    if (!p) {
        error_info->category = API_ERR_CATEGORY_UNKNOWN;
        return 0;
    }
    
    char type[128] = {0};
    char message[512] = {0};
    char details[512] = {0};
    
    if (json_extract_string(p, "type", type, sizeof(type)) == 0) {
        error_info->category = API_ERR_CATEGORY_UNKNOWN;
        
        if (strstr(type, "authentication")) {
            error_info->category = API_ERR_CATEGORY_AUTH;
        } else if (strstr(type, "rate_limit")) {
            error_info->category = API_ERR_CATEGORY_RATE_LIMIT;
        } else if (strstr(type, "invalid_request")) {
            if (strstr(p, "prompt is too long")) {
                error_info->category = API_ERR_CATEGORY_PROMPT_TOO_LONG;
            } else if (strstr(p, "image exceeds") || strstr(p, "PDF")) {
                error_info->category = API_ERR_CATEGORY_MEDIA_SIZE;
            } else {
                error_info->category = API_ERR_CATEGORY_INVALID_REQUEST;
            }
        } else if (strstr(type, "overloaded")) {
            error_info->category = API_ERR_CATEGORY_SERVER_OVERLOAD;
        }
        
        strncpy(error_info->details, type, MAX_ERROR_MESSAGE_LEN - 1);
    }
    
    if (json_extract_string(p, "message", message, sizeof(message)) == 0) {
        strncpy(error_info->message, message, MAX_ERROR_MESSAGE_LEN - 1);
        
        if (error_info->category == API_ERR_CATEGORY_UNKNOWN) {
            error_info->category = api_error_classify(0, message);
        }
    }
    
    error_info->retryable = api_error_is_retryable(error_info->category, error_info->status_code);
    
    return 0;
}

const char *api_error_format(const api_error_info_t *error_info, char *buffer, size_t buffer_size) {
    if (!error_info || !buffer || buffer_size == 0) return "";
    
    snprintf(buffer, buffer_size, "%s: %s",
        api_error_category_string(error_info->category),
        error_info->message[0] ? error_info->message : error_info->details);
    
    return buffer;
}

int api_error_parse_rate_limit_headers(
    const char *rate_limit_header,
    const char *reset_header,
    const char *overage_status_header,
    api_rate_limit_info_t *limit_info
) {
    if (!limit_info) return -1;
    
    memset(limit_info, 0, sizeof(api_rate_limit_info_t));
    
    if (rate_limit_header) {
        if (strstr(rate_limit_header, "five_hour")) {
            limit_info->type = API_RATE_LIMIT_TYPE_FIVE_HOUR;
        } else if (strstr(rate_limit_header, "seven_day_opus")) {
            limit_info->type = API_RATE_LIMIT_TYPE_SEVEN_DAY_OPUS;
        } else if (strstr(rate_limit_header, "seven_day")) {
            limit_info->type = API_RATE_LIMIT_TYPE_SEVEN_DAY;
        } else if (strstr(rate_limit_header, "overage")) {
            limit_info->type = API_RATE_LIMIT_TYPE_OVERAGE;
            limit_info->is_overage = true;
        }
    }
    
    if (reset_header) {
        limit_info->reset_at = atoll(reset_header);
    }
    
    if (overage_status_header) {
        if (strstr(overage_status_header, "allowed")) {
            limit_info->overage_allowed = true;
        }
    }
    
    return 0;
}

const char *api_rate_limit_get_message(const api_rate_limit_info_t *limit_info) {
    static char message[256];
    
    if (!limit_info) return "";
    
    const char *type_str = "";
    switch (limit_info->type) {
        case API_RATE_LIMIT_TYPE_FIVE_HOUR:
            type_str = "5-hour";
            break;
        case API_RATE_LIMIT_TYPE_SEVEN_DAY:
            type_str = "7-day";
            break;
        case API_RATE_LIMIT_TYPE_SEVEN_DAY_OPUS:
            type_str = "7-day Opus";
            break;
        case API_RATE_LIMIT_TYPE_OVERAGE:
            type_str = "Overage";
            break;
        default:
            type_str = "Rate limit";
    }
    
    if (limit_info->is_overage && limit_info->overage_allowed) {
        snprintf(message, sizeof(message), 
            "%s limit: Overage usage active. Resets at %lld",
            type_str, (long long)limit_info->reset_at);
    } else if (limit_info->is_overage) {
        snprintf(message, sizeof(message),
            "%s limit exceeded. Resets at %lld", type_str, (long long)limit_info->reset_at);
    } else {
        snprintf(message, sizeof(message),
            "%s limit reached. Resets at %lld", type_str, (long long)limit_info->reset_at);
    }
    
    return message;
}