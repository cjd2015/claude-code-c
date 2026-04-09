#include "ccode/state/store.h"

#include "ccode/utils/stddefs.h"

#define MAX_LISTENERS 64

struct ccode_store {
  void *state;
  size_t state_size;
  ccode_on_change_t on_change;
  void *on_change_user_data;
  ccode_listener_entry_t listeners[MAX_LISTENERS];
  int listener_count;
  int next_subscription_id;
};

static void ccode_store_notify_listeners(ccode_store_t *store);

ccode_store_t *ccode_store_create(
  size_t state_size,
  const void *initial_state,
  ccode_on_change_t on_change,
  void *on_change_user_data
) {
  ccode_store_t *store = (ccode_store_t *)malloc(sizeof(ccode_store_t));
  if (store == NULL) {
    return NULL;
  }

  store->state = malloc(state_size);
  if (store->state == NULL) {
    free(store);
    return NULL;
  }

  if (initial_state != NULL) {
    memcpy(store->state, initial_state, state_size);
  } else {
    memset(store->state, 0, state_size);
  }

  store->state_size = state_size;
  store->on_change = on_change;
  store->on_change_user_data = on_change_user_data;
  store->listener_count = 0;
  store->next_subscription_id = 0;

  return store;
}

void ccode_store_destroy(ccode_store_t *store) {
  if (store == NULL) {
    return;
  }

  free(store->state);
  free(store);
}

void *ccode_store_get_state(ccode_store_t *store) {
  return store != NULL ? store->state : NULL;
}

void ccode_store_set_state(ccode_store_t *store, const void *new_state) {
  if (store == NULL || new_state == NULL) {
    return;
  }

  if (store->on_change != NULL) {
    store->on_change(store->state, new_state, store->on_change_user_data);
  }

  memcpy(store->state, new_state, store->state_size);
  ccode_store_notify_listeners(store);
}

int ccode_store_subscribe(
  ccode_store_t *store,
  ccode_listener_t listener,
  void *user_data
) {
  if (store == NULL || listener == NULL || store->listener_count >= MAX_LISTENERS) {
    return -1;
  }

  int subscription_id = store->next_subscription_id++;
  store->listeners[store->listener_count].listener = listener;
  store->listeners[store->listener_count].user_data = user_data;
  store->listeners[store->listener_count].subscription_id = subscription_id;
  store->listener_count++;

  return subscription_id;
}

void ccode_store_unsubscribe(ccode_store_t *store, int subscription_id) {
  if (store == NULL || subscription_id < 0) {
    return;
  }

  for (int i = 0; i < store->listener_count; i++) {
    if (store->listeners[i].subscription_id == subscription_id) {
      for (int j = i; j < store->listener_count - 1; j++) {
        store->listeners[j] = store->listeners[j + 1];
      }
      store->listener_count--;
      break;
    }
  }
}

void ccode_store_notify(ccode_store_t *store) {
  ccode_store_notify_listeners(store);
}

static void ccode_store_notify_listeners(ccode_store_t *store) {
  if (store == NULL) {
    return;
  }

  for (int i = 0; i < store->listener_count; i++) {
    if (store->listeners[i].listener != NULL) {
      store->listeners[i].listener(store->state, store->listeners[i].user_data);
    }
  }
}