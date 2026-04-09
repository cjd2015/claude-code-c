#include "hooks/useCommandKeybindings.h"
#include "ccode/commands.h"
#include "ccode/tui.h"
#include "ccode/utils/stddefs.h"

#define CCODE_KEYBINDING_PREFIX "command:"

void ccode_keybinding_context_init(ccode_keybinding_context_t *ctx) {
  if (!ctx) return;
  ctx->action_count = 0;
  ctx->is_active = true;
}

void ccode_keybinding_context_free(ccode_keybinding_context_t *ctx) {
  if (!ctx) return;
  ctx->action_count = 0;
}

void ccode_keybinding_context_add_action(ccode_keybinding_context_t *ctx, const char *action, const char *command_name) {
  if (!ctx || !action || !command_name) return;
  if (ctx->action_count >= CCODE_MAX_COMMAND_ACTIONS) return;

  ctx->actions[ctx->action_count].action = action;
  ctx->actions[ctx->action_count].command_name = command_name;
  ctx->action_count++;
}

void ccode_keybinding_context_set_active(ccode_keybinding_context_t *ctx, bool active) {
  if (!ctx) return;
  ctx->is_active = active;
}

struct ccode_keybinding_handler {
  char action[64];
  ccode_keybinding_handler_t handler;
  void *user_data;
  struct ccode_keybinding_handler *next;
};

struct ccode_keybinding_registry {
  struct ccode_keybinding_handler *handlers;
  size_t handler_count;
};

ccode_keybinding_registry_t *ccode_keybinding_registry_create(void) {
  ccode_keybinding_registry_t *reg = (ccode_keybinding_registry_t *)malloc(sizeof(ccode_keybinding_registry_t));
  if (!reg) return NULL;
  reg->handlers = NULL;
  reg->handler_count = 0;
  return reg;
}

void ccode_keybinding_registry_destroy(ccode_keybinding_registry_t *reg) {
  if (!reg) return;
  struct ccode_keybinding_handler *curr = reg->handlers;
  while (curr) {
    struct ccode_keybinding_handler *next = curr->next;
    free(curr);
    curr = next;
  }
  reg->handlers = NULL;
  reg->handler_count = 0;
  free(reg);
}

void ccode_keybinding_registry_register_handler(ccode_keybinding_registry_t *reg, const char *action, ccode_keybinding_handler_t handler, void *user_data) {
  if (!reg || !action || !handler) return;

  if (ccode_keybinding_registry_handle_key(reg, 0) == 0) {
    return;
  }

  struct ccode_keybinding_handler *h = (struct ccode_keybinding_handler *)malloc(sizeof(struct ccode_keybinding_handler));
  if (!h) return;

  strncpy(h->action, action, sizeof(h->action) - 1);
  h->action[sizeof(h->action) - 1] = '\0';
  h->handler = handler;
  h->user_data = user_data;
  h->next = reg->handlers;
  reg->handlers = h;
  reg->handler_count++;
}

void ccode_keybinding_registry_unregister_handler(ccode_keybinding_registry_t *reg, const char *action) {
  if (!reg || !action) return;

  struct ccode_keybinding_handler **prev = &reg->handlers;
  struct ccode_keybinding_handler *curr = reg->handlers;

  while (curr) {
    if (strcmp(curr->action, action) == 0) {
      *prev = curr->next;
      free(curr);
      reg->handler_count--;
      return;
    }
    prev = &curr->next;
    curr = curr->next;
  }
}

int ccode_keybinding_registry_handle_key(ccode_keybinding_registry_t *reg, int key) {
  (void)reg;
  (void)key;
  return 0;
}

int ccode_keybinding_read_action(ccode_keybinding_registry_t *reg, const char *action) {
  if (!reg || !action) return -1;

  if (strncmp(action, CCODE_KEYBINDING_PREFIX, strlen(CCODE_KEYBINDING_PREFIX)) != 0) {
    return -1;
  }

  const char *command_name = action + strlen(CCODE_KEYBINDING_PREFIX);
  const ccode_command_t *cmd = ccode_find_command(command_name);

  if (!cmd) {
    return -1;
  }

  return 0;
}