#ifndef CCODE_BRIDGE_API_H
#define CCODE_BRIDGE_API_H

#include "bridge/types.h"
#include "bridge/pollConfig.h"

typedef struct ccode_bridge_api_client ccode_bridge_api_client_t;

typedef struct {
  char environment_id[64];
  char environment_secret[128];
} ccode_bridge_register_result_t;

typedef struct {
  char id[64];
  char type[16];
  char environment_id[64];
  char state[32];
  work_data_t data;
  char secret[512];
  char created_at[32];
} ccode_bridge_work_response_t;

ccode_bridge_api_client_t *ccode_bridge_api_client_create(const char *base_url, const char *token);
void ccode_bridge_api_client_destroy(ccode_bridge_api_client_t *client);

int ccode_bridge_register_environment(
  ccode_bridge_api_client_t *client,
  const bridge_config_t *config,
  ccode_bridge_register_result_t *result
);

int ccode_bridge_poll_for_work(
  ccode_bridge_api_client_t *client,
  const char *environment_id,
  const char *environment_secret,
  int64_t reclaim_older_than_ms,
  ccode_bridge_work_response_t *response,
  bool *has_work
);

int ccode_bridge_acknowledge_work(
  ccode_bridge_api_client_t *client,
  const char *environment_id,
  const char *work_id,
  const char *session_token
);

int ccode_bridge_stop_work(
  ccode_bridge_api_client_t *client,
  const char *environment_id,
  const char *work_id,
  bool force
);

int ccode_bridge_deregister_environment(
  ccode_bridge_api_client_t *client,
  const char *environment_id
);

#endif