#ifndef CCODE_TYPES_IDS_H
#define CCODE_TYPES_IDS_H

#include <stdbool.h>

typedef struct {
  char id[64];
} ccode_session_id_t;

typedef struct {
  char id[64];
} ccode_agent_id_t;

int ccode_is_valid_agent_id(const char *id);
int ccode_session_id_equals(const ccode_session_id_t *a, const ccode_session_id_t *b);
int ccode_agent_id_equals(const ccode_agent_id_t *a, const ccode_agent_id_t *b);

#endif