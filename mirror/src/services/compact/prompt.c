#include "prompt.h"

#include "ccode/utils/stddefs.h"

#define CCODE_COMPACT_NO_TOOLS_PREAMBLE \
  "CRITICAL: Respond with TEXT ONLY. Do NOT call any tools.\n" \
  "\n" \
  "- Do NOT use Read, Bash, Grep, Glob, Edit, Write, or ANY other tool.\n" \
  "- You already have all the context you need in the conversation above.\n" \
  "- Tool calls will be REJECTED and will waste your only turn — you will fail the task.\n" \
  "- Your entire response must be plain text: an <analysis> block followed by a <summary> block.\n" \
  "\n"

#define CCODE_COMPACT_DETAILED_ANALYSIS_BASE \
  "Before providing your final summary, wrap your analysis in <analysis> tags to organize your thoughts " \
  "and ensure you've covered all necessary points. In your analysis process:\n" \
  "\n" \
  "1. Chronologically analyze each message and section of the conversation. For each section thoroughly identify:\n" \
  "   - The user's explicit requests and intents\n" \
  "   - Your approach to addressing the user's requests\n" \
  "   - Key decisions, technical concepts and code patterns\n" \
  "   - Specific details like:\n" \
  "     - file names\n" \
  "     - full code snippets\n" \
  "     - function signatures\n" \
  "     - file edits\n" \
  "   - Errors that you ran into and how you fixed them\n" \
  "   - Pay special attention to specific user feedback that you received, especially if the user told you to do something differently.\n" \
  "2. Double-check for technical accuracy and completeness, addressing each required element thoroughly."

#define CCODE_COMPACT_DETAILED_ANALYSIS_PARTIAL \
  "Before providing your final summary, wrap your analysis in <analysis> tags to organize your thoughts " \
  "and ensure you've covered all necessary points. In your analysis process:\n" \
  "\n" \
  "1. Analyze the recent messages chronologically. For each section thoroughly identify:\n" \
  "   - The user's explicit requests and intents\n" \
  "   - Your approach to addressing the user's requests\n" \
  "   - Key decisions, technical concepts and code patterns\n" \
  "   - Specific details like:\n" \
  "     - file names\n" \
  "     - full code snippets\n" \
  "     - function signatures\n" \
  "     - file edits\n" \
  "   - Errors that you ran into and how you fixed them\n" \
  "   - Pay special attention to specific user feedback that you received, especially if the user told you to do something differently.\n" \
  "2. Double-check for technical accuracy and completeness, addressing each required element thoroughly."

#define CCODE_COMPACT_BASE_PROMPT \
  "Your task is to create a detailed summary of the conversation so far, paying close attention to the user's explicit requests " \
  "and your previous actions. This summary should be thorough in capturing technical details, code patterns, and architectural decisions " \
  "that would be essential for continuing development work without losing context.\n" \
  "\n" \
  CCODE_COMPACT_DETAILED_ANALYSIS_BASE \
  "\n" \
  "Your summary should include the following sections:\n" \
  "\n" \
  "1. Primary Request and Intent: Capture all of the user's explicit requests and intents in detail\n" \
  "2. Key Technical Concepts: List all important technical concepts, technologies, and frameworks discussed.\n" \
  "3. Files and Code Sections: Enumerate specific files and code sections examined, modified, or created. " \
  "   Pay special attention to the most recent messages and include full code snippets where applicable " \
  "   and include a summary of why this file read or edit is important.\n" \
  "4. Errors and fixes: List all errors that you ran into, and how you fixed them. " \
  "   Pay special attention to specific user feedback that you received, especially if the user told you to do something differently.\n" \
  "5. Problem Solving: Document problems solved and any ongoing troubleshooting efforts.\n" \
  "6. All user messages: List ALL user messages that are not tool results. These are critical for understanding the users' feedback and changing intent.\n" \
  "7. Pending Tasks: Outline any pending tasks that you have explicitly been asked to work on.\n" \
  "8. Current Work: Describe in detail precisely what was being worked on immediately before this summary request, " \
  "   paying special attention to the most recent messages from both user and assistant. " \
  "   Include file names and code snippets where applicable.\n" \
  "9. Optional Next Step: List the next step that you will take that is related to the most recent work you were doing. " \
  "   IMPORTANT: ensure that this step is DIRECTLY in line with the user's most recent explicit requests, " \
  "   and the task you were working on immediately before this summary request. " \
  "   If your last task was concluded, then only list next steps if they are explicitly in line with the users request. " \
  "   Do not start on tangential requests or really old requests that were already completed without confirming with the user first.\n" \
  "   If there is a next step, include direct quotes from the most recent conversation showing exactly what task you were working on " \
  "   and where you left off. This should be verbatim to ensure there's no drift in task interpretation.\n" \
  "\n" \
  "Please provide your summary based on the conversation so far, following this structure and ensuring precision and thoroughness in your response.\n" \
  "\n" \
  "There may be additional summarization instructions provided in the included context. If so, remember to follow these instructions when creating the above summary."

#define CCODE_COMPACT_PARTIAL_PROMPT \
  "Your task is to create a detailed summary of the RECENT portion of the conversation — the messages that follow earlier retained context. " \
  "The earlier messages are being kept intact and do NOT need to be summarized. " \
  "Focus your summary on what was discussed, learned, and accomplished in the recent messages only.\n" \
  "\n" \
  CCODE_COMPACT_DETAILED_ANALYSIS_PARTIAL \
  "\n" \
  "Your summary should include the following sections:\n" \
  "\n" \
  "1. Primary Request and Intent: Capture the user's explicit requests and intents from the recent messages\n" \
  "2. Key Technical Concepts: List important technical concepts, technologies, and frameworks discussed recently.\n" \
  "3. Files and Code Sections: Enumerate specific files and code sections examined, modified, or created. " \
  "   Include full code snippets where applicable and include a summary of why this file read or edit is important.\n" \
  "4. Errors and fixes: List errors encountered and how they were fixed.\n" \
  "5. Problem Solving: Document problems solved and any ongoing troubleshooting efforts.\n" \
  "6. All user messages: List ALL user messages from the recent portion that are not tool results.\n" \
  "7. Pending Tasks: Outline any pending tasks from the recent messages.\n" \
  "8. Current Work: Describe precisely what was being being worked on immediately before this summary request.\n" \
  "9. Optional Next Step: List the next step related to the most recent work. Include direct quotes from the most recent conversation.\n" \
  "\n" \
  "Please provide your summary based on the RECENT messages only (after the retained earlier context), " \
  "following this structure and ensuring precision and thoroughness in your response."

#define CCODE_COMPACT_PARTIAL_UP_TO_PROMPT \
  "Your task is to create a detailed summary of this conversation. This summary will be placed at the start of a continuing session; " \
  "newer messages that build on this context will follow after your summary (you do not see them here). " \
  "Summarize thoroughly so that someone reading only your summary and then the newer messages can fully understand what happened and continue the work.\n" \
  "\n" \
  CCODE_COMPACT_DETAILED_ANALYSIS_BASE \
  "\n" \
  "Your summary should include the following sections:\n" \
  "\n" \
  "1. Primary Request and Intent: Capture the user's explicit requests and intents in detail\n" \
  "2. Key Technical Concepts: List all important technical concepts, technologies, and frameworks discussed.\n" \
  "3. Files and Code Sections: Enumerate specific files and code sections examined, modified, or created. " \
  "   Include full code snippets where applicable and include a summary of why this file read or edit is important.\n" \
  "4. Errors and fixes: List errors encountered and how they were fixed.\n" \
  "5. Problem Solving: Document problems solved and any ongoing troubleshooting efforts.\n" \
  "6. All user messages: List ALL user messages that are not tool results.\n" \
  "7. Pending Tasks: Outline any pending tasks.\n" \
  "8. Work Completed: Describe what was accomplished by the end of this portion.\n" \
  "9. Context for Continuing Work: Summarize any context, decisions, or state that would be needed " \
  "   to understand and continue the work in subsequent messages.\n" \
  "\n" \
  "Please provide your summary following this structure, ensuring precision and thoroughness in your response."

#define CCODE_COMPACT_NO_TOOLS_TRAILER \
  "\n\nREMINDER: Do NOT call any tools. Respond with plain text only — " \
  "an <analysis> block followed by a <summary> block. " \
  "Tool calls will be rejected and you will fail the task."

#define CCODE_COMPACT_BASE_SUMMARY_MESSAGE \
  "This session is being continued from a previous conversation that ran out of context. " \
  "The summary below covers the earlier portion of the conversation.\n"

#define CCODE_COMPACT_TRANSCRIPT_HINT \
  "\n\nIf you need specific details from before compaction (like exact code snippets, error messages, or content you generated), " \
  "read the full transcript at: "

#define CCODE_COMPACT_RECENT_PRESERVED_HINT \
  "\n\nRecent messages are preserved verbatim."

#define CCODE_COMPACT_CONTINUE_HINT \
  "\nContinue the conversation from where it left off without asking the user any further questions. " \
  "Resume directly — do not acknowledge the summary, do not recap what was happening, " \
  "do not preface with \"I'll continue\" or similar. Pick up the last task as if the break never happened."

static size_t ccode_strlen(const char *s) {
  return s ? strlen(s) : 0;
}

static char *ccode_strdup(const char *s) {
  if (!s) return NULL;
  size_t len = strlen(s);
  char *copy = malloc(len + 1);
  if (copy) {
    memcpy(copy, s, len + 1);
  }
  return copy;
}

static char *ccode_strconcat(const char *a, const char *b) {
  if (!a && !b) return NULL;
  if (!a) return ccode_strdup(b);
  if (!b) return ccode_strdup(a);
  
  size_t len_a = strlen(a);
  size_t len_b = strlen(b);
  char *result = malloc(len_a + len_b + 1);
  if (result) {
    memcpy(result, a, len_a);
    memcpy(result + len_a, b, len_b + 1);
  }
  return result;
}

static char *ccode_strconcat3(const char *a, const char *b, const char *c) {
  char *ab = ccode_strconcat(a, b);
  if (!ab) return NULL;
  char *abc = ccode_strconcat(ab, c);
  free(ab);
  return abc;
}

char *ccode_get_compact_prompt(const char *custom_instructions) {
  char *prompt = ccode_strconcat(CCODE_COMPACT_NO_TOOLS_PREAMBLE, CCODE_COMPACT_BASE_PROMPT);
  
  if (custom_instructions && custom_instructions[0]) {
    char *with_instructions = ccode_strconcat3(prompt, "\n\nAdditional Instructions:\n", custom_instructions);
    free(prompt);
    prompt = with_instructions;
  }
  
  if (prompt) {
    char *with_trailer = ccode_strconcat(prompt, CCODE_COMPACT_NO_TOOLS_TRAILER);
    free(prompt);
    prompt = with_trailer;
  }
  
  return prompt;
}

char *ccode_get_partial_compact_prompt(const char *custom_instructions, ccode_compact_direction_t direction) {
  const char *template = (direction == CCODE_COMPACT_DIRECTION_UP_TO) 
    ? CCODE_COMPACT_PARTIAL_UP_TO_PROMPT 
    : CCODE_COMPACT_PARTIAL_PROMPT;
  
  char *prompt = ccode_strconcat(CCODE_COMPACT_NO_TOOLS_PREAMBLE, template);
  
  if (custom_instructions && custom_instructions[0]) {
    char *with_instructions = ccode_strconcat3(prompt, "\n\nAdditional Instructions:\n", custom_instructions);
    free(prompt);
    prompt = with_instructions;
  }
  
  if (prompt) {
    char *with_trailer = ccode_strconcat(prompt, CCODE_COMPACT_NO_TOOLS_TRAILER);
    free(prompt);
    prompt = with_trailer;
  }
  
  return prompt;
}

char *ccode_format_compact_summary(const char *summary) {
  if (!summary) return NULL;
  
  char *result = ccode_strdup(summary);
  return result;
}

char *ccode_get_compact_user_summary_message(
  const char *summary,
  bool suppress_follow_up_questions,
  const char *transcript_path,
  bool recent_messages_preserved
) {
  char *formatted_summary = ccode_format_compact_summary(summary);
  if (!formatted_summary) return NULL;
  
  char *base_summary = ccode_strconcat(CCODE_COMPACT_BASE_SUMMARY_MESSAGE, formatted_summary);
  free(formatted_summary);
  
  if (transcript_path && transcript_path[0]) {
    char *with_transcript = ccode_strconcat3(base_summary, CCODE_COMPACT_TRANSCRIPT_HINT, transcript_path);
    free(base_summary);
    base_summary = with_transcript;
  }
  
  if (recent_messages_preserved) {
    char *with_recent = ccode_strconcat(base_summary, CCODE_COMPACT_RECENT_PRESERVED_HINT);
    free(base_summary);
    base_summary = with_recent;
  }
  
  if (suppress_follow_up_questions) {
    char *continuation = ccode_strconcat(base_summary, CCODE_COMPACT_CONTINUE_HINT);
    free(base_summary);
    base_summary = continuation;
  }
  
  return base_summary;
}

void ccode_compact_prompt_free(char *prompt) {
  free(prompt);
}