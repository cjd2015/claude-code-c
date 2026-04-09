#ifndef CCODE_CONSTANTS_COMMON_H
#define CCODE_CONSTANTS_COMMON_H

#include <time.h>

void ccode_get_local_iso_date(char *output, size_t output_size);
void ccode_get_local_month_year(char *output, size_t output_size);
void ccode_get_session_start_date(char *output, size_t output_size);

#endif