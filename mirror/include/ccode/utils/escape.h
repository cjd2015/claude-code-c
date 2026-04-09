#ifndef CCODE_UTILS_ESCAPE_H
#define CCODE_UTILS_ESCAPE_H

#include <stddef.h>

char *ccode_escape_xml(const char *str);
char *ccode_escape_xml_attr(const char *str);
char *ccode_escape_xml_inplace(char *str);
char *ccode_escape_reg_exp(const char *str);
char *ccode_escape_json_string(const char *str);
void ccode_escape_xml_to_buffer(const char *src, char *dest, size_t dest_size);

#endif