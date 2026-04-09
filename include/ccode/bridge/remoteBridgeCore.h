#ifndef CCODE_BRIDGE_REMOTE_BRIDGE_CORE_H
#define CCODE_BRIDGE_REMOTE_BRIDGE_CORE_H

#include "ccode/bridge/types.h"
#include "ccode/bridge/pollConfig.h"

typedef struct ccode_remote_bridge ccode_remote_bridge_t;

typedef void (*ccode_bridge_log_fn)(const char *message);

ccode_remote_bridge_t *ccode_remote_bridge_create(const bridge_config_t *config);
int ccode_remote_bridge_start(ccode_remote_bridge_t *bridge);
void ccode_remote_bridge_stop(ccode_remote_bridge_t *bridge);
void ccode_remote_bridge_destroy(ccode_remote_bridge_t *bridge);

#endif