#ifndef CCODE_BRIDGE_WORK_SECRET_H
#define CCODE_BRIDGE_WORK_SECRET_H

#include <stdbool.h>

int ccode_decode_work_secret(const char *secret, void *work_secret);
int ccode_build_sdk_url(const char *api_base_url, const char *session_id, char *output, size_t output_size);
bool ccode_same_session_id(const char *a, const char *b);
int ccode_build_ccr_v2_sdk_url(const char *api_base_url, const char *session_id, char *output, size_t output_size);

#endif