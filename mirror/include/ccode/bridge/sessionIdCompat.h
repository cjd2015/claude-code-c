#ifndef CCODE_BRIDGE_SESSION_ID_COMPAT_H
#define CCODE_BRIDGE_SESSION_ID_COMPAT_H

#include <stdbool.h>

bool ccode_to_compat_session_id(const char *session_id, char *output, size_t output_size);
bool ccode_from_compat_session_id(const char *session_id, char *output, size_t output_size);

#endif