#ifndef CCODE_STATE_STORE_H
#define CCODE_STATE_STORE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ccode_store ccode_store_t;

typedef void (*ccode_on_change_t)(void *state, const void *transition, void *user_data);
typedef void (*ccode_listener_t)(const void *state, void *user_data);

typedef struct {
  ccode_listener_t listener;
  void *user_data;
  int subscription_id;
} ccode_listener_entry_t;

ccode_store_t *ccode_store_create(
  size_t state_size,
  const void *initial_state,
  ccode_on_change_t on_change,
  void *on_change_user_data
);

void ccode_store_destroy(ccode_store_t *store);

void *ccode_store_get_state(ccode_store_t *store);

void ccode_store_set_state(ccode_store_t *store, const void *new_state);

int ccode_store_subscribe(
  ccode_store_t *store,
  ccode_listener_t listener,
  void *user_data
);

void ccode_store_unsubscribe(ccode_store_t *store, int subscription_id);

void ccode_store_notify(ccode_store_t *store);

#ifdef __cplusplus
}
#endif

#endif