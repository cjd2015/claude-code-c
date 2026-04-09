#ifndef CCODE_SERVICES_COMPACT_PROMPT_H
#define CCODE_SERVICES_COMPACT_PROMPT_H

#include <stdbool.h>
#include <stddef.h>

#include "compact.h"

char *ccode_get_compact_prompt(const char *custom_instructions);
char *ccode_get_partial_compact_prompt(
  const char *custom_instructions,
  ccode_compact_direction_t direction
);

char *ccode_format_compact_summary(const char *summary);

char *ccode_get_compact_user_summary_message(
  const char *summary,
  bool suppress_follow_up_questions,
  const char *transcript_path,
  bool recent_messages_preserved
);

void ccode_compact_prompt_free(char *prompt);

#endif