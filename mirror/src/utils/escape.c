#include "utils/escape.h"
#include "ccode/utils/stddefs.h"

static const char *xml_escapes[][2] = {
  {"&", "&amp;"},
  {"<", "&lt;"},
  {">", "&gt;"},
  {NULL, NULL}
};

void ccode_escape_xml_to_buffer(const char *src, char *dest, size_t dest_size) {
  if (src == NULL || dest == NULL || dest_size == 0) {
    if (dest != NULL && dest_size > 0) dest[0] = '\0';
    return;
  }
  
  size_t src_len = strlen(src);
  size_t dest_idx = 0;
  
  for (size_t i = 0; i < src_len && dest_idx < dest_size - 1; i++) {
    char c = src[i];
    const char *replacement = NULL;
    
    if (c == '&') replacement = "&amp;";
    else if (c == '<') replacement = "&lt;";
    else if (c == '>') replacement = "&gt;";
    
    if (replacement != NULL) {
      size_t rep_len = strlen(replacement);
      if (dest_idx + rep_len < dest_size) {
        memcpy(dest + dest_idx, replacement, rep_len);
        dest_idx += rep_len;
      }
    } else {
      dest[dest_idx++] = c;
    }
  }
  dest[dest_idx] = '\0';
}

char *ccode_escape_xml(const char *str) {
  if (str == NULL) return NULL;
  
  size_t len = strlen(str);
  size_t extra = 0;
  for (size_t i = 0; i < len; i++) {
    if (str[i] == '&' || str[i] == '<' || str[i] == '>') {
      extra += 4;
    }
  }
  
  char *result = (char *)malloc(len + extra + 1);
  if (result == NULL) return NULL;
  
  ccode_escape_xml_to_buffer(str, result, len + extra + 1);
  return result;
}

char *ccode_escape_xml_attr(const char *str) {
  if (str == NULL) return NULL;
  
  char *xml_escaped = ccode_escape_xml(str);
  if (xml_escaped == NULL) return NULL;
  
  size_t len = strlen(xml_escaped);
  size_t extra = 0;
  for (size_t i = 0; i < len; i++) {
    if (xml_escaped[i] == '"' || xml_escaped[i] == '\'') {
      extra += 5;
    }
  }
  
  char *result = (char *)malloc(len + extra + 1);
  if (result == NULL) {
    free(xml_escaped);
    return NULL;
  }
  
  size_t dest_idx = 0;
  for (size_t i = 0; i < len; i++) {
    char c = xml_escaped[i];
    if (c == '"') {
      memcpy(result + dest_idx, "&quot;", 6);
      dest_idx += 6;
    } else if (c == '\'') {
      memcpy(result + dest_idx, "&apos;", 6);
      dest_idx += 6;
    } else {
      result[dest_idx++] = c;
    }
  }
  result[dest_idx] = '\0';
  free(xml_escaped);
  return result;
}

char *ccode_escape_xml_inplace(char *str) {
  if (str == NULL) return NULL;
  char *escaped = ccode_escape_xml(str);
  if (escaped != NULL) {
    strcpy(str, escaped);
    free(escaped);
  }
  return str;
}

char *ccode_escape_reg_exp(const char *str) {
  if (str == NULL) return NULL;
  
  static const char special[] = {'.', '+', '?', '^', '$', '{', '}', '[', ']', '|', '(', ')', '\\'};
  size_t len = strlen(str);
  size_t extra = 0;
  
  for (size_t i = 0; i < len; i++) {
    for (size_t j = 0; j < sizeof(special); j++) {
      if (str[i] == special[j]) {
        extra++;
        break;
      }
    }
  }
  
  char *result = (char *)malloc(len + extra + 1);
  if (result == NULL) return NULL;
  
  size_t dest_idx = 0;
  for (size_t i = 0; i < len; i++) {
    int is_special = 0;
    for (size_t j = 0; j < sizeof(special); j++) {
      if (str[i] == special[j]) {
        result[dest_idx++] = '\\';
        is_special = 1;
        break;
      }
    }
    if (!is_special) {
      result[dest_idx++] = str[i];
    }
  }
  result[dest_idx] = '\0';
  return result;
}

char *ccode_escape_json_string(const char *str) {
  if (str == NULL) return NULL;
  
  size_t len = strlen(str);
  size_t extra = 0;
  for (size_t i = 0; i < len; i++) {
    if (str[i] == '"' || str[i] == '\\' || str[i] == '\n' || str[i] == '\r' || str[i] == '\t') {
      extra++;
    }
  }
  
  char *result = (char *)malloc(len + extra + 1);
  if (result == NULL) return NULL;
  
  size_t dest_idx = 0;
  for (size_t i = 0; i < len; i++) {
    char c = str[i];
    if (c == '"') {
      result[dest_idx++] = '\\';
      result[dest_idx++] = '"';
    } else if (c == '\\') {
      result[dest_idx++] = '\\';
      result[dest_idx++] = '\\';
    } else if (c == '\n') {
      result[dest_idx++] = '\\';
      result[dest_idx++] = 'n';
    } else if (c == '\r') {
      result[dest_idx++] = '\\';
      result[dest_idx++] = 'r';
    } else if (c == '\t') {
      result[dest_idx++] = '\\';
      result[dest_idx++] = 't';
    } else {
      result[dest_idx++] = c;
    }
  }
  result[dest_idx] = '\0';
  return result;
}