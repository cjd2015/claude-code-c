#ifndef CCODE_BRIDGE_REPL_BRIDGE_H
#define CCODE_BRIDGE_REPL_BRIDGE_H

#include "ccode/bridge/types.h"

typedef struct ccode_repl_bridge ccode_repl_bridge_t;

ccode_repl_bridge_t *ccode_repl_bridge_create(const bridge_config_t *config);
int ccode_repl_bridge_connect(ccode_repl_bridge_t *bridge);
void ccode_repl_bridge_disconnect(ccode_repl_bridge_t *bridge);
void ccode_repl_bridge_destroy(ccode_repl_bridge_t *bridge);

#endif