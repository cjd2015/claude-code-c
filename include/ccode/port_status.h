#ifndef CCODE_PORT_STATUS_H
#define CCODE_PORT_STATUS_H

#include <stddef.h>

typedef struct ccode_core_module {
  const char *key;
  const char *source_module;
  const char *mapped_source;
  const char *mapped_header;
  const char *category;
  const char *status;
  const char *stub_symbol;
} ccode_core_module_t;

const ccode_core_module_t *ccode_core_module_registry(size_t *count);
const ccode_core_module_t *ccode_find_core_module(const char *key);
void ccode_print_port_status(void);
int ccode_print_core_module_detail(const char *key);

#endif
