#include "services/api/bootstrap.h"
#include "services/api/api.h"
#include "utils/envUtils.h"
#include "ccode/utils/stddefs.h"

#define BOOTSTRAP_CACHE_FILE "bootstrap_cache.json"
#define BOOTSTRAP_CACHE_TTL_MS (3600000)
#define BOOTSTRAP_ENDPOINT "/api/claude_cli/bootstrap"
#define BOOTSTRAP_TIMEOUT_MS 5000

static int bootstrap_enabled = 1;

int api_bootstrap_init(void) {
    char *env_val = getenv("CLAUDE_CODE_DISABLE_BOOTSTRAP");
    if (env_val && (strcmp(env_val, "1") == 0 || strcmp(env_val, "true") == 0)) {
        bootstrap_enabled = 0;
    }
    return 0;
}

bool api_bootstrap_is_enabled(void) {
    return bootstrap_enabled != 0;
}

bool api_bootstrap_has_data(const api_bootstrap_data_t *data) {
    return data != NULL && data->fetched && 
           (data->client_data != NULL || data->model_option_count > 0);
}

const char *api_bootstrap_get_client_data(const api_bootstrap_data_t *data) {
    if (!data) return NULL;
    return data->client_data;
}

const char *api_bootstrap_get_model_option(const api_bootstrap_data_t *data, int index) {
    if (!data || index < 0 || index >= data->model_option_count) return NULL;
    return data->additional_model_options[index];
}

int api_bootstrap_get_model_option_count(const api_bootstrap_data_t *data) {
    if (!data) return 0;
    return data->model_option_count;
}

static int parse_bootstrap_response(const char *json, api_bootstrap_data_t *data) {
    if (!json || !data) return -1;
    
    memset(data, 0, sizeof(api_bootstrap_data_t));
    data->fetched = false;
    
    const char *client_data_start = strstr(json, "\"client_data\"");
    if (client_data_start) {
        const char *colon = strchr(client_data_start, ':');
        if (colon) {
            const char *start = strchr(colon, '{');
            const char *end = strchr(colon, '}');
            if (start && end && end > start) {
                size_t len = end - start + 1;
                data->client_data = (char *)malloc(len + 1);
                if (data->client_data) {
                    memcpy(data->client_data, start, len);
                    data->client_data[len] = '\0';
                }
            }
        }
    }
    
    const char *options_start = strstr(json, "\"additional_model_options\"");
    if (options_start) {
        const char *array_start = strchr(options_start, '[');
        const char *array_end = strchr(options_start, ']');
        
        if (array_start && array_end && array_end > array_start) {
            int count = 0;
            const char *p = array_start;
            while ((p = strstr(p + 1, "model")) != NULL && p < array_end) {
                count++;
            }
            
            if (count > 0) {
                data->additional_model_options = (char **)malloc(count * sizeof(char *));
                if (data->additional_model_options) {
                    data->model_option_count = count;
                    
                    p = array_start;
                    int idx = 0;
                    while ((p = strstr(p + 1, "\"model\":")) != NULL && idx < count) {
                        const char *colon = strchr(p, ':');
                        const char *quote = strchr(colon + 1, '"');
                        const char *end_quote = quote ? strchr(quote + 1, '"') : NULL;
                        
                        if (colon && quote && end_quote) {
                            size_t len = end_quote - quote - 1;
                            data->additional_model_options[idx] = (char *)malloc(len + 1);
                            if (data->additional_model_options[idx]) {
                                memcpy(data->additional_model_options[idx], quote + 1, len);
                                data->additional_model_options[idx][len] = '\0';
                            }
                            idx++;
                        }
                    }
                }
            }
        }
    }
    
    data->fetched = true;
    data->last_fetch_time = time(NULL) * 1000;
    
    return 0;
}

int api_bootstrap_fetch(const char *api_key, api_bootstrap_data_t *data) {
    if (!api_bootstrap_is_enabled()) {
        return 0;
    }
    
    if (!api_key || !data) return -1;
    
    api_client_t *client = api_client_create();
    if (!client) return -1;
    
    api_client_set_api_key(client, api_key);
    api_client_set_base_url(client, "https://api.anthropic.com");
    api_client_set_timeout(client, BOOTSTRAP_TIMEOUT_MS);
    api_client_add_header(client, "anthropic-beta", "prompt-caching-2024-07-31");
    
    api_response_t response;
    int result = api_client_post(client, BOOTSTRAP_ENDPOINT, "{}", &response);
    
    if (result == 0 && response.status_code == 200) {
        parse_bootstrap_response(response.body, data);
    }
    
    api_response_free(&response);
    api_client_destroy(client);
    
    return result;
}

void api_bootstrap_free(api_bootstrap_data_t *data) {
    if (!data) return;
    
    if (data->client_data) {
        free(data->client_data);
    }
    
    for (int i = 0; i < data->model_option_count; i++) {
        if (data->additional_model_options[i]) {
            free(data->additional_model_options[i]);
        }
    }
    
    if (data->additional_model_options) {
        free(data->additional_model_options);
    }
    
    memset(data, 0, sizeof(api_bootstrap_data_t));
}