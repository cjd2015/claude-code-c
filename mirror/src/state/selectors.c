#include "ccode/state/selectors.h"

#include "ccode/utils/stddefs.h"

int ccode_select_is_loading(const ccode_app_state_t *state) {
  return state != NULL ? state->loading : 0;
}

int ccode_select_has_error(const ccode_app_state_t *state) {
  return state != NULL ? state->error : 0;
}

const char *ccode_select_error_message(const ccode_app_state_t *state) {
  return state != NULL ? state->error_message : "";
}

int ccode_select_is_authenticated(const ccode_app_state_t *state) {
  return state != NULL ? state->authenticated : 0;
}

int ccode_select_has_api_key(const ccode_app_state_t *state) {
  return state != NULL ? state->has_api_key : 0;
}

int ccode_select_is_streaming(const ccode_app_state_t *state) {
  return state != NULL ? state->streaming : 0;
}

int ccode_select_prompt_count(const ccode_app_state_t *state) {
  return state != NULL ? state->prompt_count : 0;
}

int ccode_select_tool_suggested(const ccode_app_state_t *state) {
  return state != NULL ? state->tool_suggested : 0;
}

const char *ccode_select_suggested_tool(const ccode_app_state_t *state) {
  return state != NULL ? state->suggested_tool : "";
}

int ccode_select_transcript_messages(const ccode_app_state_t *state) {
  return state != NULL ? state->transcript_messages : 0;
}