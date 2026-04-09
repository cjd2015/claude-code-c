#include "ccode/bridge/pollConfig.h"
#include "ccode/utils/stddefs.h"

void ccode_get_default_poll_config(poll_interval_config_t *config) {
  if (config == NULL) return;
  
  config->poll_interval_ms_not_at_capacity = DEFAULT_POLL_INTERVAL_MS_NOT_AT_CAPACITY;
  config->poll_interval_ms_at_capacity = DEFAULT_POLL_INTERVAL_MS_AT_CAPACITY;
  config->non_exclusive_heartbeat_interval_ms = 0;
  config->multisession_poll_interval_ms_not_at_capacity = DEFAULT_POLL_INTERVAL_MS_NOT_AT_CAPACITY;
  config->multisession_poll_interval_ms_partial_capacity = DEFAULT_POLL_INTERVAL_MS_NOT_AT_CAPACITY;
  config->multisession_poll_interval_ms_at_capacity = DEFAULT_POLL_INTERVAL_MS_AT_CAPACITY;
  config->reclaim_older_than_ms = DEFAULT_RECLAIM_OLDER_THAN_MS;
  config->session_keepalive_interval_v2_ms = DEFAULT_SESSION_KEEPALIVE_INTERVAL_V2_MS;
}