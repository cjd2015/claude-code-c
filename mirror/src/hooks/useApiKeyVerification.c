#include "useApiKeyVerification.h"

#include "ccode/utils/stddefs.h"

#ifdef _WIN32
#define CCODE_GETENV getenv
#else
#define CCODE_GETENV getenv
#endif

static bool g_anthropic_auth_enabled = true;
static bool g_claude_ai_subscriber = false;

bool is_anthropic_auth_enabled(void) {
    const char *env_val = CCODE_GETENV("ANTHROPIC_AUTH_ENABLED");
    if (env_val != NULL && strcmp(env_val, "false") == 0) {
        return false;
    }
    return g_anthropic_auth_enabled;
}

bool is_claude_ai_subscriber(void) {
    const char *env_val = CCODE_GETENV("CLAUDE_SUBSCRIPTION");
    if (env_val != NULL && strcmp(env_val, "true") == 0) {
        g_claude_ai_subscriber = true;
    }
    return g_claude_ai_subscriber;
}

static char *get_api_key_from_env(void) {
    const char *api_key = CCODE_GETENV("ANTHROPIC_API_KEY");
    if (api_key != NULL && api_key[0] != '\0') {
        char *result = (char *)malloc(strlen(api_key) + 1);
        if (result) {
            strcpy(result, api_key);
        }
        return result;
    }
    return NULL;
}

static char *get_api_key_from_config(void) {
    const char *config_path = getenv("CLAUDE_CONFIG_DIR");
    if (config_path == NULL) {
#ifdef _WIN32
        config_path = getenv("USERPROFILE");
#else
        config_path = getenv("HOME");
#endif
    }
    if (config_path == NULL) {
        return NULL;
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/.claude-code-c.json", config_path);
    
    FILE *f = fopen(path, "r");
    if (!f) {
        return NULL;
    }
    
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char *content = (char *)malloc(len + 1);
    if (!content) {
        fclose(f);
        return NULL;
    }
    
    fread(content, 1, len, f);
    content[len] = '\0';
    fclose(f);
    
    char *api_key = NULL;
    char *key_start = strstr(content, "\"api_key\"");
    if (key_start) {
        char *colon = strchr(key_start, ':');
        if (colon) {
            char *quote = strchr(colon, '"');
            if (quote) {
                char *end_quote = strchr(quote + 1, '"');
                if (end_quote) {
                    size_t key_len = end_quote - quote - 1;
                    api_key = (char *)malloc(key_len + 1);
                    if (api_key) {
                        memcpy(api_key, quote + 1, key_len);
                        api_key[key_len] = '\0';
                    }
                }
            }
        }
    }
    
    free(content);
    return api_key;
}

static verification_status_t verify_api_key(const char *api_key) {
    if (api_key == NULL || api_key[0] == '\0') {
        return VERIFICATION_STATUS_MISSING;
    }
    
    if (strncmp(api_key, "sk-ant-", 7) == 0) {
        return VERIFICATION_STATUS_VALID;
    }
    
    return VERIFICATION_STATUS_INVALID;
}

api_key_verification_result_t *api_key_verification_create(void) {
    api_key_verification_result_t *result = 
        (api_key_verification_result_t *)malloc(sizeof(api_key_verification_result_t));
    if (!result) {
        return NULL;
    }
    
    memset(result, 0, sizeof(*result));
    
    if (!is_anthropic_auth_enabled() || is_claude_ai_subscriber()) {
        result->status = VERIFICATION_STATUS_VALID;
        return result;
    }
    
    char *env_key = get_api_key_from_env();
    if (env_key != NULL) {
        free(env_key);
        result->status = VERIFICATION_STATUS_LOADING;
        return result;
    }
    
    char *config_key = get_api_key_from_config();
    if (config_key != NULL) {
        free(config_key);
        result->status = VERIFICATION_STATUS_LOADING;
        return result;
    }
    
    result->status = VERIFICATION_STATUS_MISSING;
    return result;
}

void api_key_verification_destroy(api_key_verification_result_t *result) {
    if (result) {
        if (result->error_message) {
            free(result->error_message);
        }
        free(result);
    }
}

void api_key_verification_verify(api_key_verification_result_t *result) {
    if (!result) {
        return;
    }
    
    if (!is_anthropic_auth_enabled() || is_claude_ai_subscriber()) {
        result->status = VERIFICATION_STATUS_VALID;
        return;
    }
    
    char *api_key = NULL;
    char *source = NULL;
    
    api_key = get_api_key_from_env();
    if (api_key) {
        source = "env";
    } else {
        api_key = get_api_key_from_config();
        if (api_key) {
            source = "config";
        }
    }
    
    if (!api_key) {
        result->status = VERIFICATION_STATUS_MISSING;
        if (result->error_message) {
            free(result->error_message);
        }
        result->error_message = NULL;
        return;
    }
    
    verification_status_t new_status = verify_api_key(api_key);
    
    if (new_status == VERIFICATION_STATUS_INVALID) {
        if (result->error_message) {
            free(result->error_message);
        }
        result->error_message = (char *)malloc(64);
        if (result->error_message) {
            strcpy(result->error_message, "API key format is invalid");
        }
    }
    
    result->status = new_status;
    
    free(api_key);
}