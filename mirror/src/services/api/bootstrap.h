#ifndef API_BOOTSTRAP_H
#define API_BOOTSTRAP_H

#include <stdbool.h>

typedef struct {
    char *client_data;
    char **additional_model_options;
    int model_option_count;
    bool fetched;
    long long last_fetch_time;
} api_bootstrap_data_t;

typedef void (*api_bootstrap_callback_t)(const api_bootstrap_data_t *data, void *user_data);

int api_bootstrap_init(void);
int api_bootstrap_fetch(const char *api_key, api_bootstrap_data_t *data);
void api_bootstrap_free(api_bootstrap_data_t *data);

bool api_bootstrap_is_enabled(void);
bool api_bootstrap_has_data(const api_bootstrap_data_t *data);
const char *api_bootstrap_get_client_data(const api_bootstrap_data_t *data);
const char *api_bootstrap_get_model_option(const api_bootstrap_data_t *data, int index);
int api_bootstrap_get_model_option_count(const api_bootstrap_data_t *data);

#endif