#ifndef CCODE_STATE_SELECTORS_H
#define CCODE_STATE_SELECTORS_H

#include "ccode/types/app_state.h"

#ifdef __cplusplus
extern "C" {
#endif

int ccode_select_is_loading(const ccode_app_state_t *state);

int ccode_select_has_error(const ccode_app_state_t *state);

const char *ccode_select_error_message(const ccode_app_state_t *state);

int ccode_select_is_authenticated(const ccode_app_state_t *state);

int ccode_select_has_api_key(const ccode_app_state_t *state);

int ccode_select_is_streaming(const ccode_app_state_t *state);

int ccode_select_prompt_count(const ccode_app_state_t *state);

int ccode_select_tool_suggested(const ccode_app_state_t *state);

const char *ccode_select_suggested_tool(const ccode_app_state_t *state);

int ccode_select_transcript_messages(const ccode_app_state_t *state);

#ifdef __cplusplus
}
#endif

#endif