#ifndef CCODE_BRIDGE_REPL_BRIDGE_TRANSPORT_H
#define CCODE_BRIDGE_REPL_BRIDGE_TRANSPORT_H

#include "bridge/types.h"

typedef struct ccode_repl_bridge_transport ccode_repl_bridge_transport_t;

ccode_repl_bridge_transport_t *ccode_transport_create(const char *url);
int ccode_transport_connect(ccode_repl_bridge_transport_t *transport);
void ccode_transport_disconnect(ccode_repl_bridge_transport_t *transport);
void ccode_transport_destroy(ccode_repl_bridge_transport_t *transport);

#endif