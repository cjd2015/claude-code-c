#ifndef CCODE_USE_COMMAND_KEYBINDINGS_H
#define CCODE_USE_COMMAND_KEYBINDINGS_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_MAX_COMMAND_ACTIONS 32

typedef struct {
  const char *action;
  const char *command_name;
} ccode_command_action_t;

typedef struct {
  ccode_command_action_t actions[CCODE_MAX_COMMAND_ACTIONS];
  size_t action_count;
  bool is_active;
} ccode_keybinding_context_t;

typedef void (*ccode_keybinding_handler_t)(const char *command, void *user_data);

void ccode_keybinding_context_init(ccode_keybinding_context_t *ctx);
void ccode_keybinding_context_free(ccode_keybinding_context_t *ctx);
void ccode_keybinding_context_add_action(ccode_keybinding_context_t *ctx, const char *action, const char *command_name);
void ccode_keybinding_context_set_active(ccode_keybinding_context_t *ctx, bool active);

typedef struct ccode_keybinding_registry ccode_keybinding_registry_t;

ccode_keybinding_registry_t *ccode_keybinding_registry_create(void);
void ccode_keybinding_registry_destroy(ccode_keybinding_registry_t *reg);
void ccode_keybinding_registry_register_handler(ccode_keybinding_registry_t *reg, const char *action, ccode_keybinding_handler_t handler, void *user_data);
void ccode_keybinding_registry_unregister_handler(ccode_keybinding_registry_t *reg, const char *action);
int ccode_keybinding_registry_handle_key(ccode_keybinding_registry_t *reg, int key);

int ccode_keybinding_read_action(ccode_keybinding_registry_t *reg, const char *action);

#endif