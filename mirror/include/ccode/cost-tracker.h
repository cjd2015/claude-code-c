#ifndef CCODE_MIRROR_INCLUDE_CCODE_COST_TRACKER_H
#define CCODE_MIRROR_INCLUDE_CCODE_COST_TRACKER_H

#include <stddef.h>

typedef struct ccode_cost_snapshot {
  size_t turn_prompt_chars;
  size_t turn_completion_chars;
  size_t turn_input_tokens_estimate;
  size_t turn_output_tokens_estimate;
  size_t total_input_tokens_estimate;
  size_t total_output_tokens_estimate;
  double turn_cost_usd;
  double total_cost_usd;
} ccode_cost_snapshot_t;

typedef struct ccode_cost_tracker {
  size_t total_prompt_chars;
  size_t total_completion_chars;
  size_t total_input_tokens_estimate;
  size_t total_output_tokens_estimate;
  double total_cost_usd;
  size_t turn_count;
} ccode_cost_tracker_t;

void ccode_cost_tracker_init(ccode_cost_tracker_t *tracker);
void ccode_cost_tracker_reset(ccode_cost_tracker_t *tracker);
void ccode_cost_tracker_record_turn(
  ccode_cost_tracker_t *tracker,
  size_t prompt_chars,
  size_t completion_chars,
  ccode_cost_snapshot_t *snapshot
);

#endif
