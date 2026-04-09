#include "ccode/bridge/remoteBridgeCore.h"
#include "ccode/bridge/types.h"
#include "ccode/utils/stddefs.h"

struct ccode_remote_bridge {
  bridge_config_t config;
};

ccode_remote_bridge_t *ccode_remote_bridge_create(const bridge_config_t *config) {
  ccode_remote_bridge_t *bridge = malloc(sizeof(ccode_remote_bridge_t));
  if (bridge == NULL) return NULL;
  
  if (config != NULL) {
    bridge->config = *config;
  }
  
  return bridge;
}

int ccode_remote_bridge_start(ccode_remote_bridge_t *bridge) {
  (void)bridge;
  return -1;
}

void ccode_remote_bridge_stop(ccode_remote_bridge_t *bridge) {
  (void)bridge;
}

void ccode_remote_bridge_destroy(ccode_remote_bridge_t *bridge) {
  if (bridge != NULL) {
    free(bridge);
  }
}