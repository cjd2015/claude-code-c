#ifndef CCODE_BRIDGE_POLL_CONFIG_H
#define CCODE_BRIDGE_POLL_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

#define DEFAULT_POLL_INTERVAL_MS_NOT_AT_CAPACITY 2000
#define DEFAULT_POLL_INTERVAL_MS_AT_CAPACITY 600000
#define DEFAULT_RECLAIM_OLDER_THAN_MS 5000
#define DEFAULT_SESSION_KEEPALIVE_INTERVAL_V2_MS 120000

typedef struct {
  int32_t poll_interval_ms_not_at_capacity;
  int32_t poll_interval_ms_at_capacity;
  int32_t non_exclusive_heartbeat_interval_ms;
  int32_t multisession_poll_interval_ms_not_at_capacity;
  int32_t multisession_poll_interval_ms_partial_capacity;
  int32_t multisession_poll_interval_ms_at_capacity;
  int32_t reclaim_older_than_ms;
  int32_t session_keepalive_interval_v2_ms;
} poll_interval_config_t;

void ccode_get_default_poll_config(poll_interval_config_t *config);

#endif