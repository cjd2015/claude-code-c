#include "services/api/api.h"
#include "utils/envUtils.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#pragma comment(lib, "winhttp.lib")
#else

#endif

struct api_client {
    api_config_t config;
    api_error_t last_error;
    char error_detail[512];
};

static const char *DEFAULT_BASE_URL = "https://api.anthropic.com";
static const char *DEFAULT_VERSION = "2023-06-01";

static const char *error_strings[] = {
    "No error",
    "Network error",
    "Authentication error",
    "Rate limit exceeded",
    "Invalid request",
    "Server error",
    "Request timeout",
    "JSON parse error",
    "Unknown error"
};

const char *api_client_error_string(api_error_t error) {
    if (error >= 0 && error < sizeof(error_strings)/sizeof(error_strings[0])) {
        return error_strings[error];
    }
    return "Unknown error";
}

api_client_t *api_client_create(void) {
    api_client_t *client = (api_client_t *)malloc(sizeof(api_client_t));
    if (client == NULL) return NULL;
    
    memset(client, 0, sizeof(api_client_t));
    strncpy(client->config.base_url, DEFAULT_BASE_URL, API_MAX_URL_LEN - 1);
    strncpy(client->config.version, DEFAULT_VERSION, 31);
    client->config.timeout_ms = 300000;
    client->config.max_retries = 3;
    client->config.debug = false;
    
    return client;
}

void api_client_destroy(api_client_t *client) {
    if (client != NULL) {
        free(client);
    }
}

int api_client_init(api_client_t *client, const api_config_t *config) {
    if (client == NULL || config == NULL) return -1;
    
    client->config = *config;
    return 0;
}

int api_client_set_api_key(api_client_t *client, const char *api_key) {
    if (client == NULL || api_key == NULL) return -1;
    strncpy(client->config.api_key, api_key, API_MAX_API_KEY_LEN - 1);
    return 0;
}

int api_client_set_base_url(api_client_t *client, const char *url) {
    if (client == NULL || url == NULL) return -1;
    strncpy(client->config.base_url, url, API_MAX_URL_LEN - 1);
    return 0;
}

int api_client_set_timeout(api_client_t *client, int timeout_ms) {
    if (client == NULL || timeout_ms <= 0) return -1;
    client->config.timeout_ms = timeout_ms;
    return 0;
}

int api_client_set_max_retries(api_client_t *client, int retries) {
    if (client == NULL || retries < 0) return -1;
    client->config.max_retries = retries;
    return 0;
}

int api_client_add_header(api_client_t *client, const char *key, const char *value) {
    if (client == NULL || key == NULL || value == NULL) return -1;
    if (client->config.custom_header_count >= API_MAX_HEADERS) return -1;
    
    api_header_t *header = &client->config.custom_headers[client->config.custom_header_count];
    strncpy(header->key, key, 63);
    strncpy(header->value, value, 255);
    client->config.custom_header_count++;
    
    return 0;
}

api_error_t api_client_get_last_error(api_client_t *client) {
    if (client == NULL) return API_ERROR_UNKNOWN;
    return client->last_error;
}

#ifdef _WIN32

static int http_request(
    const char *host,
    const char *path,
    const char *method,
    const char *api_key,
    const char *version,
    const char *body,
    api_header_t *headers,
    int header_count,
    int timeout_ms,
    api_response_t *response
) {
    wchar_t wHost[256];
    MultiByteToWideChar(CP_UTF8, 0, host, -1, wHost, 256);
    
    HINTERNET session = WinHttpOpen(L"ClaudeCodeC/1.0",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME,
                                     WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return -1;
    
    HINTERNET connect = WinHttpConnect(session, wHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connect) {
        WinHttpCloseHandle(session);
        return -1;
    }
    
    wchar_t wPath[512];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wPath, 512);
    
    HINTERNET request = WinHttpOpenRequest(connect, 
        method ? L"POST" : L"GET", wPath,
        NULL, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE);
    if (!request) {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return -1;
    }
    
    DWORD timeout = (DWORD)timeout_ms;
    WinHttpSetOption(request, WINHTTP_OPTION_CONNECT_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(request, WINHTTP_OPTION_SEND_TIMEOUT, &timeout, sizeof(timeout));
    WinHttpSetOption(request, WINHTTP_OPTION_RECEIVE_TIMEOUT, &timeout, sizeof(timeout));
    
    wchar_t wHeaders[2048] = L"";
    
    if (api_key && api_key[0]) {
        wcscat(wHeaders, L"x-api-key: ");
        wchar_t wApiKey[256];
        MultiByteToWideChar(CP_UTF8, 0, api_key, -1, wApiKey, 256);
        wcscat(wHeaders, wApiKey);
        wcscat(wHeaders, L"\r\n");
    }
    
    if (version && version[0]) {
        wcscat(wHeaders, L"anthropic-version: ");
        wchar_t wVersion[64];
        MultiByteToWideChar(CP_UTF8, 0, version, -1, wVersion, 64);
        wcscat(wHeaders, wVersion);
        wcscat(wHeaders, L"\r\n");
    }
    
    wcscat(wHeaders, L"Content-Type: application/json\r\n");
    
    for (int i = 0; i < header_count; i++) {
        wchar_t wKey[128], wValue[512];
        MultiByteToWideChar(CP_UTF8, 0, headers[i].key, -1, wKey, 128);
        MultiByteToWideChar(CP_UTF8, 0, headers[i].value, -1, wValue, 512);
        wcscat(wHeaders, wKey);
        wcscat(wHeaders, L": ");
        wcscat(wHeaders, wValue);
        wcscat(wHeaders, L"\r\n");
    }
    
    WinHttpAddRequestHeaders(request, wHeaders, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);
    
    if (body && strlen(body) > 0) {
        DWORD bodyLen = (DWORD)strlen(body);
        if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                               (LPVOID)body, bodyLen, bodyLen, 0)) {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connect);
            WinHttpCloseHandle(session);
            return -1;
        }
    } else {
        if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                               NULL, 0, 0, 0)) {
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(connect);
            WinHttpCloseHandle(session);
            return -1;
        }
    }
    
    WinHttpReceiveResponse(request, NULL);
    
    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                       WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, 0);
    response->status_code = (int)status;
    
    char *buffer = (char *)malloc(65536);
    if (!buffer) {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return -1;
    }
    
    DWORD bytesRead = 0;
    size_t totalRead = 0;
    
    while (WinHttpReadData(request, buffer + totalRead, 
                          65535 - (DWORD)totalRead, &bytesRead) && 
           bytesRead > 0) {
        totalRead += bytesRead;
        if (totalRead >= 65535) break;
    }
    
    buffer[totalRead] = '\0';
    response->body = buffer;
    response->body_size = totalRead;
    
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    
    return 0;
}

#else

typedef struct {
    char *data;
    size_t size;
    size_t capacity;
} curl_buffer_t;

static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    curl_buffer_t *buf = (curl_buffer_t *)userp;
    
    if (buf->size + realsize >= buf->capacity) {
        size_t new_cap = buf->capacity * 2 + realsize;
        char *new_buf = (char *)realloc(buf->data, new_cap);
        if (!new_buf) return 0;
        buf->data = new_buf;
        buf->capacity = new_cap;
    }
    
    memcpy(buf->data + buf->size, contents, realsize);
    buf->size += realsize;
    buf->data[buf->size] = '\0';
    
    return realsize;
}

static int http_request_curl(
    const char *url,
    const char *method,
    const char *api_key,
    const char *version,
    const char *body,
    api_header_t *headers,
    int header_count,
    int timeout_ms,
    api_response_t *response
) {
    CURL *curl = curl_easy_init();
    if (!curl) return -1;
    
    curl_buffer_t buf = {0};
    buf.capacity = 65536;
    buf.data = (char *)malloc(buf.capacity);
    if (!buf.data) {
        curl_easy_cleanup(curl);
        return -1;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, (long)timeout_ms);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    
    struct curl_slist *header_list = NULL;
    
    char auth_header[512];
    if (api_key && api_key[0]) {
        snprintf(auth_header, sizeof(auth_header), "x-api-key: %s", api_key);
        header_list = curl_slist_append(header_list, auth_header);
    }
    
    if (version && version[0]) {
        char version_header[128];
        snprintf(version_header, sizeof(version_header), "anthropic-version: %s", version);
        header_list = curl_slist_append(header_list, version_header);
    }
    
    header_list = curl_slist_append(header_list, "Content-Type: application/json");
    
    for (int i = 0; i < header_count; i++) {
        char header[768];
        snprintf(header, sizeof(header), "%s: %s", headers[i].key, headers[i].value);
        header_list = curl_slist_append(header_list, header);
    }
    
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
    
    if (body && strlen(body) > 0) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
    }
    
    CURLcode res = curl_easy_perform(curl);
    
    long response_code;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
    response->status_code = (int)response_code;
    response->body = buf.data;
    response->body_size = buf.size;
    
    curl_slist_free_all(header_list);
    curl_easy_cleanup(curl);
    
    return res != CURLE_OK ? -1 : 0;
}

#endif

int api_client_post(
    api_client_t *client,
    const char *endpoint,
    const char *json_body,
    api_response_t *response
) {
    if (client == NULL || endpoint == NULL || response == NULL) return -1;
    
    memset(response, 0, sizeof(api_response_t));
    client->last_error = API_ERROR_NONE;
    
    char url[1024];
    snprintf(url, sizeof(url), "%s%s", client->config.base_url, endpoint);
    
    int attempt = 0;
    int max_retries = client->config.max_retries;
    
    while (attempt <= max_retries) {
        int result;
        
#ifdef _WIN32
        char host[256];
        if (strncmp(client->config.base_url, "https://", 9) == 0) {
            strncpy(host, client->config.base_url + 8, sizeof(host) - 1);
        } else if (strncmp(client->config.base_url, "http://", 7) == 0) {
            strncpy(host, client->config.base_url + 7, sizeof(host) - 1);
        } else {
            strncpy(host, client->config.base_url, sizeof(host) - 1);
        }
        char *slash = strchr(host, '/');
        if (slash) *slash = '\0';
        
        result = http_request(host, endpoint, "POST",
                            client->config.api_key,
                            client->config.version,
                            json_body,
                            client->config.custom_headers,
                            client->config.custom_header_count,
                            client->config.timeout_ms,
                            response);
#else
        result = http_request_curl(url, "POST",
                                  client->config.api_key,
                                  client->config.version,
                                  json_body,
                                  client->config.custom_headers,
                                  client->config.custom_header_count,
                                  client->config.timeout_ms,
                                  response);
#endif
        
        if (result == 0) {
            if (response->status_code >= 200 && response->status_code < 300) {
                return 0;
            }
            
            if (response->status_code == 429) {
                client->last_error = API_ERROR_RATE_LIMIT;
                if (attempt < max_retries) {
                    int delay = (attempt + 1) * 1000;
                    Sleep(delay);
                    attempt++;
                    continue;
                }
            } else if (response->status_code == 401 || response->status_code == 403) {
                client->last_error = API_ERROR_AUTH;
            } else if (response->status_code >= 500) {
                client->last_error = API_ERROR_SERVER;
                if (attempt < max_retries) {
                    int delay = (attempt + 1) * 2000;
                    Sleep(delay);
                    attempt++;
                    continue;
                }
            } else if (response->status_code == 0) {
                client->last_error = API_ERROR_NETWORK;
            } else {
                client->last_error = API_ERROR_INVALID_REQUEST;
            }
            
            return -1;
        }
        
        client->last_error = API_ERROR_NETWORK;
        attempt++;
    }
    
    return -1;
}

int api_client_post_streaming(
    api_client_t *client,
    const char *endpoint,
    const char *json_body,
    void (*callback)(const char *chunk, size_t len, void *user_data),
    void *user_data
) {
    if (client == NULL || endpoint == NULL || callback == NULL) return -1;
    
    client->last_error = API_ERROR_NONE;
    
    return -1;
}

void api_response_free(api_response_t *response) {
    if (response != NULL) {
        if (response->body != NULL) {
            free(response->body);
        }
        if (response->request_id != NULL) {
            free(response->request_id);
        }
        if (response->error_type != NULL) {
            free(response->error_type);
        }
        if (response->error_message != NULL) {
            free(response->error_message);
        }
    }
}

char *api_create_message_request(
    const char *model,
    const char *system_prompt,
    const char **messages,
    int message_count,
    const char *tools_json,
    int max_tokens,
    bool stream
) {
    if (!model) return NULL;
    
    size_t estimate = 512 + strlen(model) + (system_prompt ? strlen(system_prompt) : 0);
    for (int i = 0; i < message_count; i++) {
        estimate += messages[i] ? strlen(messages[i]) : 0;
    }
    if (tools_json) estimate += strlen(tools_json);
    
    char *json = (char *)malloc(estimate);
    if (!json) return NULL;
    
    int offset = 0;
    offset += snprintf(json + offset, estimate - offset,
        "{\"model\":\"%s\",\"max_tokens\":%d,\"stream\":%s,",
        model, max_tokens, stream ? "true" : "false");
    
    if (system_prompt && strlen(system_prompt) > 0) {
        offset += snprintf(json + offset, estimate - offset,
            "\"system\":[{\"type\":\"text\",\"text\":\""]);
        
        const char *p = system_prompt;
        while (*p) {
            if (*p == '"' || *p == '\\') {
                json[offset++] = '\\';
            }
            json[offset++] = *p++;
        }
        offset += snprintf(json + offset, estimate - offset, "\"}],");
    }
    
    offset += snprintf(json + offset, estimate - offset, "\"messages\":[");
    for (int i = 0; i < message_count; i++) {
        if (i > 0) offset += snprintf(json + offset, estimate - offset, ",");
        if (messages[i]) {
            offset += snprintf(json + offset, estimate - offset, "%s", messages[i]);
        }
    }
    offset += snprintf(json + offset, estimate - offset, "]");
    
    if (tools_json && strlen(tools_json) > 0) {
        offset += snprintf(json + offset, estimate - offset, ",\"tools\":%s", tools_json);
    }
    
    offset += snprintf(json + offset, estimate - offset, "}");
    
    return json;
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
        return 0;
    }
    
    return -1;
}

char *api_parse_response_content(const char *json_response) {
    if (!json_response) return NULL;
    
    static char content[16384];
    
    const char *content_start = strstr(json_response, "\"content\"");
    if (!content_start) return NULL;
    
    const char *p = strchr(content_start, '[');
    if (!p) return NULL;
    
    const char *text_start = strstr(p, "\"text\"");
    if (!text_start) return NULL;
    
    p = strchr(text_start, ':');
    if (!p) return NULL;
    p++;
    
    while (*p == ' ' || *p == '\t') p++;
    
    if (*p == '"') {
        p++;
        const char *end = strchr(p, '"');
        if (!end) return NULL;
        
        size_t len = end - p;
        if (len >= sizeof(content)) len = sizeof(content) - 1;
        
        memcpy(content, p, len);
        content[len] = '\0';
        
        return content;
    }
    
    return NULL;
}

char *api_parse_response_error(const char *json_response) {
    if (!json_response) return NULL;
    
    static char error[1024];
    error[0] = '\0';
    
    const char *error_obj = strstr(json_response, "\"error\"");
    if (!error_obj) return NULL;
    
    const char *p = strchr(error_obj, '{');
    if (!p) return NULL;
    
    char type[128], msg[512];
    
    if (json_extract_string(p, "type", type, sizeof(type)) == 0) {
        strncpy(error, type, sizeof(error) - 1);
    }
    
    if (json_extract_string(p, "message", msg, sizeof(msg)) == 0) {
        if (error[0]) strcat(error, ": ");
        strncat(error, msg, sizeof(error) - strlen(error) - 1);
    }
    
    return error[0] ? error : NULL;
}

int api_parse_usage(const char *json_response, int *input_tokens, int *output_tokens) {
    if (!json_response) return -1;
    
    if (input_tokens) {
        if (json_extract_string(json_response, "input_tokens", input_tokens) != 0) {
            *input_tokens = 0;
        }
    }
    
    if (output_tokens) {
        if (json_extract_string(json_response, "output_tokens", output_tokens) != 0) {
            *output_tokens = 0;
        }
    }
    
    return 0;
}

api_message_t *api_parse_message_array(const char *json, int *count) {
    if (!json || !count) return NULL;
    
    *count = 0;
    return NULL;
}

void api_message_array_free(api_message_t *messages, int count) {
    if (!messages) return;
    
    for (int i = 0; i < count; i++) {
        if (messages[i].content) {
            for (int j = 0; j < messages[i].content_count; j++) {
                free(messages[i].content[j].text);
                free(messages[i].content[j].type);
                free(messages[i].content[j].id);
                free(messages[i].content[j].name);
                free(messages[i].content[j].input);
            }
            free(messages[i].content);
        }
    }
    
    free(messages);
}