#include "useExitOnCtrlCD.h"
#include "ccode/tui.h"
#include "ccode/utils/stddefs.h"

static exit_state_t g_exit_state = { .pending = false, .key_name = "" };
static bool g_is_active = true;
static clock_t g_last_press_time = 0;

static void clear_pending(void) {
  g_exit_state.pending = false;
  g_exit_state.key_name[0] = '\0';
}

exit_state_t use_exit_on_ctrl_cd(exit_callback_t on_exit) {
  return use_exit_on_ctrl_cd_on_interrupt(on_exit, NULL);
}

exit_state_t use_exit_on_ctrl_cd_on_interrupt(exit_callback_t on_exit, exit_callback_t on_interrupt) {
  if (!g_is_active) {
    return g_exit_state;
  }

  if (ccode_tui_check_interrupt()) {
    if (on_interrupt != NULL) {
      on_interrupt();
    }

    clock_t now = clock();
    double elapsed_ms = (double)(now - g_last_press_time) / (CLOCKS_PER_SEC / 1000.0);

    if (g_exit_state.pending && elapsed_ms <= DOUBLE_PRESS_TIMEOUT_MS) {
      if (g_exit_state.key_name[0] != '\0') {
        printf("\nExiting...\n");
      }
      clear_pending();
      if (on_exit != NULL) {
        on_exit();
      }
      exit(0);
    } else {
      g_exit_state.pending = true;
      strncpy(g_exit_state.key_name, "Ctrl-C", sizeof(g_exit_state.key_name) - 1);
      g_exit_state.key_name[sizeof(g_exit_state.key_name) - 1] = '\0';
      printf("\nPress Ctrl-C again to exit (or Ctrl-D)\n");
      fflush(stdout);
      g_last_press_time = now;
    }
  }

  return g_exit_state;
}

void use_exit_on_ctrl_cd_check(void) {
  clock_t now = clock();
  double elapsed_ms = (double)(now - g_last_press_time) / (CLOCKS_PER_SEC / 1000.0);

  if (g_exit_state.pending && elapsed_ms > DOUBLE_PRESS_TIMEOUT_MS) {
    clear_pending();
  }
}

void use_exit_on_ctrl_cd_set_active(bool active) {
  g_is_active = active;
}

bool use_exit_on_ctrl_cd_is_pending(void) {
  return g_exit_state.pending;
}

const char *use_exit_on_ctrl_cd_get_key_name(void) {
  return g_exit_state.key_name;
}