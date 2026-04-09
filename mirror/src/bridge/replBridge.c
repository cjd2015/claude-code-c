#include "ccode/bridge/replBridge.h"
#include "ccode/utils/stddefs.h"

struct ccode_repl_bridge {
  int fd;
};

ccode_repl_bridge_t *ccode_repl_bridge_create(const bridge_config_t *config) {
  (void)config;
  return NULL;
}

int ccode_repl_bridge_connect(ccode_repl_bridge_t *bridge) {
  (void)bridge;
  return -1;
}

void ccode_repl_bridge_disconnect(ccode_repl_bridge_t *bridge) {
  (void)bridge;
}

void ccode_repl_bridge_destroy(ccode_repl_bridge_t *bridge) {
  if (bridge != NULL) {
    free(bridge);
  }
}