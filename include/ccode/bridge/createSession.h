#ifndef CCODE_BRIDGE_CREATE_SESSION_H
#define CCODE_BRIDGE_CREATE_SESSION_H

#include "bridge/types.h"

int ccode_create_remote_session(const bridge_config_t *config, char *session_id, size_t session_id_size);

#endif