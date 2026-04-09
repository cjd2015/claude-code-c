#ifndef USE_EXIT_ON_CTRL_CD_H
#define USE_EXIT_ON_CTRL_CD_H

#include <stdbool.h>
#include <stdint.h>

#define DOUBLE_PRESS_TIMEOUT_MS 800

typedef struct {
  bool pending;
  char key_name[16];
} exit_state_t;

typedef void (*exit_callback_t)(void);

exit_state_t use_exit_on_ctrl_cd(exit_callback_t on_exit);
exit_state_t use_exit_on_ctrl_cd_on_interrupt(exit_callback_t on_exit, exit_callback_t on_interrupt);
void use_exit_on_ctrl_cd_check(void);
void use_exit_on_ctrl_cd_set_active(bool active);
bool use_exit_on_ctrl_cd_is_pending(void);
const char *use_exit_on_ctrl_cd_get_key_name(void);

#endif