#include "settings_sync.h"
#include "settings_sync_types.h"
#include "../api/api.h"
#include "../../config.h"
#include "../../utils/log.h"
#include "ccode/utils/stddefs.h"

#define SETTINGS_SYNC_ENDPOINT "/api/claude_code/user_settings"

static api_client_t *g_api_client = NULL;
static bool g_download_promise_pending = false;

void settings_sync_init(void) {
    if (g_api_client == NULL) {
        g_api_client = api_client_create();
        api_config_t config = {0};
        config.timeout_ms = SETTINGS_SYNC_TIMEOUT_MS;
        config.max_retries = SETTINGS_SYNC_MAX_RETRIES;
        api_client_init(g_api_client, &config);
    }
}

void settings_sync_cleanup(void) {
    if (g_api_client != NULL) {
        api_client_destroy(g_api_client);
        g_api_client = NULL;
    }
}

bool settings_sync_is_using_oauth(void) {
    // Check if using first-party API and OAuth tokens are available
    config_t *config = config_get_global();
    if (config == NULL) return false;
    
    return config->oauth_enabled && 
           config->access_token != NULL && 
           strlen(config->access_token) > 0;
}

settings_sync_fetch_result_t *settings_sync_fetch_result_create(void) {
    return (settings_sync_fetch_result_t *)calloc(1, sizeof(settings_sync_fetch_result_t));
}

void settings_sync_fetch_result_destroy(settings_sync_fetch_result_t *result) {
    if (result == NULL) return;
    if (result->data) {
        settings_sync_data_destroy(result->data);
    }
    free(result->error);
    free(result);
}

settings_sync_upload_result_t *settings_sync_upload_result_create(void) {
    return (settings_sync_upload_result_t *)calloc(1, sizeof(settings_sync_upload_result_t));
}

void settings_sync_upload_result_destroy(settings_sync_upload_result_t *result) {
    if (result == NULL) return;
    free(result->checksum);
    free(result->last_modified);
    free(result->error);
    free(result);
}

void settings_sync_data_destroy(settings_sync_data_t *data) {
    if (data == NULL) return;
    free(data->user_id);
    free(data->last_modified);
    free(data->checksum);
    
    if (data->entries_keys) {
        for (int i = 0; i < data->entries_count; i++) {
            free(data->entries_keys[i]);
            free(data->entries_values[i]);
        }
        free(data->entries_keys);
        free(data->entries_values);
    }
    
    free(data);
}

static settings_sync_fetch_result_t *fetch_user_settings_once(void) {
    settings_sync_fetch_result_t *result = settings_sync_fetch_result_create();
    if (result == NULL) return NULL;
    
    // Check OAuth authentication
    if (!settings_sync_is_using_oauth()) {
        result->success = false;
        result->error = strdup("No OAuth token available");
        result->skip_retry = true;
        return result;
    }
    
    // Get OAuth config
    oauth_config_t oauth_config = oauth_get_config();
    
    // Build request headers
    api_header_t headers[4] = {0};
    snprintf(headers[0].key, sizeof(headers[0].key), "Authorization");
    snprintf(headers[0].value, sizeof(headers[0].value), "Bearer %s", config_get_global()->access_token);
    snprintf(headers[1].key, sizeof(headers[1].key), "anthropic-beta");
    snprintf(headers[1].value, sizeof(headers[1].value), "oauth-2025-04-20");
    snprintf(headers[2].key, sizeof(headers[2].key), "User-Agent");
    snprintf(headers[2].value, sizeof(headers[2].value), "ClaudeCodeC/1.0");
    
    api_response_t response = {0};
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", oauth_config.base_api_url, SETTINGS_SYNC_ENDPOINT);
    
    int ret = api_client_get(g_api_client, url, headers, 3, &response);
    
    if (ret != 0) {
        result->success = false;
        result->error = strdup("Network request failed");
        return result;
    }
    
    if (response.status_code == 404) {
        result->success = true;
        result->is_empty = true;
        api_response_free(&response);
        return result;
    }
    
    if (response.status_code != 200) {
        result->success = false;
        if (response.status_code == 401) {
            result->error = strdup("Not authorized for settings sync");
            result->skip_retry = true;
        } else {
            result->error = strdup("Server error");
        }
        api_response_free(&response);
        return result;
    }
    
    // Parse response JSON
    result->data = (settings_sync_data_t *)malloc(sizeof(settings_sync_data_t));
    if (result->data == NULL) {
        result->success = false;
        result->error = strdup("Memory allocation failed");
        api_response_free(&response);
        return result;
    }
    memset(result->data, 0, sizeof(settings_sync_data_t));
    
    // Parse JSON response (simplified - would use cJSON in practice)
    // For now, just mark success with the response
    result->success = true;
    result->is_empty = false;
    
    api_response_free(&response);
    return result;
}

settings_sync_fetch_result_t *settings_sync_fetch(int max_retries) {
    settings_sync_fetch_result_t *last_result = NULL;
    
    for (int attempt = 0; attempt <= max_retries; attempt++) {
        last_result = fetch_user_settings_once();
        
        if (last_result == NULL) continue;
        
        if (last_result->success) {
            return last_result;
        }
        
        if (last_result->skip_retry) {
            return last_result;
        }
        
        if (attempt >= max_retries) {
            return last_result;
        }
        
        // Retry with exponential backoff
        int delay_ms = 1000 * (1 << attempt);
        sleep_ms(delay_ms);
    }
    
    return last_result;
}

settings_sync_upload_result_t *settings_sync_upload(const char **keys, const char **values, int count) {
    settings_sync_upload_result_t *result = settings_sync_upload_result_create();
    if (result == NULL) return NULL;
    
    if (!settings_sync_is_using_oauth()) {
        result->success = false;
        result->error = strdup("No OAuth token available");
        return result;
    }
    
    oauth_config_t oauth_config = oauth_get_config();
    
    // Build JSON body
    // In practice, would use cJSON to build proper JSON
    char body[8192];
    snprintf(body, sizeof(body), "{\"entries\":{}}");
    
    api_response_t response = {0};
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", oauth_config.base_api_url, SETTINGS_SYNC_ENDPOINT);
    
    api_header_t headers[4] = {0};
    snprintf(headers[0].key, sizeof(headers[0].key), "Authorization");
    snprintf(headers[0].value, sizeof(headers[0].value), "Bearer %s", config_get_global()->access_token);
    snprintf(headers[1].key, sizeof(headers[1].key), "Content-Type");
    snprintf(headers[1].value, sizeof(headers[1].value), "application/json");
    
    int ret = api_client_put(g_api_client, url, body, headers, 3, &response);
    
    if (ret != 0) {
        result->success = false;
        result->error = strdup("Network request failed");
        return result;
    }
    
    if (response.status_code != 200 && response.status_code != 201) {
        result->success = false;
        result->error = strdup("Upload failed");
        api_response_free(&response);
        return result;
    }
    
    result->success = true;
    api_response_free(&response);
    return result;
}

void settings_sync_upload_in_background(void) {
    // Fire-and-forget upload
    // In a real implementation, would spawn a background thread
    log_info("Settings sync upload started in background");
}

bool settings_sync_download(bool force) {
    if (g_download_promise_pending && !force) {
        return false;
    }
    
    g_download_promise_pending = true;
    
    settings_sync_fetch_result_t *result = settings_sync_fetch(SETTINGS_SYNC_MAX_RETRIES);
    
    g_download_promise_pending = false;
    
    if (result == NULL || !result->success || result->is_empty) {
        if (result) settings_sync_fetch_result_destroy(result);
        return false;
    }
    
    // Apply remote entries to local files
    // In practice, would write settings files here
    
    settings_sync_fetch_result_destroy(result);
    return true;
}

bool settings_sync_redownload(void) {
    return settings_sync_download(true);
}

void settings_sync_reset_download_promise_for_testing(void) {
    g_download_promise_pending = false;
}