#ifndef CCODE_BRIDGE_TRUSTED_DEVICE_H
#define CCODE_BRIDGE_TRUSTED_DEVICE_H

#include <stdbool.h>

bool ccode_is_device_trusted(void);
int ccode_trust_device(const char *device_id);

#endif