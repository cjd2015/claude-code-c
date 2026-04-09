#ifndef CCODE_BRIDGE_INIT_REPL_BRIDGE_H
#define CCODE_BRIDGE_INIT_REPL_BRIDGE_H

#include <stdbool.h>

typedef struct ccode_bridge_handle ccode_bridge_handle_t;

ccode_bridge_handle_t *ccode_init_repl_bridge(void);
void ccode_destroy_bridge_handle(ccode_bridge_handle_t *handle);
bool ccode_is_bridge_connected(ccode_bridge_handle_t *handle);

#endif