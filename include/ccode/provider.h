#ifndef CCODE_PROVIDER_H
#define CCODE_PROVIDER_H

#include <stddef.h>

#define CCODE_PROVIDER_NAME_MAX 64
#define CCODE_PROVIDER_MODEL_MAX 128
#define CCODE_PROVIDER_PATH_MAX 1024
#define CCODE_PROVIDER_ERROR_MAX 512

typedef struct ccode_provider_state {
  int enabled;
  char config_path[CCODE_PROVIDER_PATH_MAX];
  char active_provider[CCODE_PROVIDER_NAME_MAX];
  char active_model[CCODE_PROVIDER_MODEL_MAX];
} ccode_provider_state_t;

typedef struct ccode_provider_message {
  const char *role;
  const char *content;
} ccode_provider_message_t;

typedef struct ccode_provider_response {
  int success;
  char *text;
  char error[CCODE_PROVIDER_ERROR_MAX];
} ccode_provider_response_t;

int ccode_provider_state_init(ccode_provider_state_t *state);
void ccode_provider_print_status(const ccode_provider_state_t *state);
int ccode_provider_set_active_provider(ccode_provider_state_t *state, const char *provider_name);
int ccode_provider_set_model(ccode_provider_state_t *state, const char *model_name);
void ccode_provider_response_dispose(ccode_provider_response_t *response);
int ccode_provider_stream_chat(
  const ccode_provider_state_t *state,
  const ccode_provider_message_t *messages,
  size_t message_count,
  ccode_provider_response_t *response,
  int echo_output
);

#endif
