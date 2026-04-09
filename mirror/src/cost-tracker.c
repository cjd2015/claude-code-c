#include "ccode/cost_tracker.h"

#define CCODE_ESTIMATED_INPUT_TOKEN_USD 0.000003
#define CCODE_ESTIMATED_OUTPUT_TOKEN_USD 0.000015

static size_t ccode_estimate_tokens_from_chars(size_t characters) {
  if (characters == 0) {
    return 0;
  }

  return (characters + 3) / 4;
}

void ccode_cost_tracker_init(ccode_cost_tracker_t *tracker) {
  ccode_cost_tracker_reset(tracker);
}

void ccode_cost_tracker_reset(ccode_cost_tracker_t *tracker) {
  if (tracker == NULL) {
    return;
  }

  tracker->total_prompt_chars = 0;
  tracker->total_completion_chars = 0;
  tracker->total_input_tokens_estimate = 0;
  tracker->total_output_tokens_estimate = 0;
  tracker->total_cost_usd = 0.0;
  tracker->turn_count = 0;
}

void ccode_cost_tracker_record_turn(
  ccode_cost_tracker_t *tracker,
  size_t prompt_chars,
  size_t completion_chars,
  ccode_cost_snapshot_t *snapshot
) {
  size_t input_tokens;
  size_t output_tokens;
  double turn_cost;

  if (tracker == NULL || snapshot == NULL) {
    return;
  }

  input_tokens = ccode_estimate_tokens_from_chars(prompt_chars);
  output_tokens = ccode_estimate_tokens_from_chars(completion_chars);
  turn_cost =
    ((double)input_tokens * CCODE_ESTIMATED_INPUT_TOKEN_USD) +
    ((double)output_tokens * CCODE_ESTIMATED_OUTPUT_TOKEN_USD);

  tracker->total_prompt_chars += prompt_chars;
  tracker->total_completion_chars += completion_chars;
  tracker->total_input_tokens_estimate += input_tokens;
  tracker->total_output_tokens_estimate += output_tokens;
  tracker->total_cost_usd += turn_cost;
  tracker->turn_count += 1;

  snapshot->turn_prompt_chars = prompt_chars;
  snapshot->turn_completion_chars = completion_chars;
  snapshot->turn_input_tokens_estimate = input_tokens;
  snapshot->turn_output_tokens_estimate = output_tokens;
  snapshot->total_input_tokens_estimate = tracker->total_input_tokens_estimate;
  snapshot->total_output_tokens_estimate = tracker->total_output_tokens_estimate;
  snapshot->turn_cost_usd = turn_cost;
  snapshot->total_cost_usd = tracker->total_cost_usd;
}
