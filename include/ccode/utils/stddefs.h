#ifndef CCODE_UTILS_STDDEFS_H
#define CCODE_UTILS_STDDEFS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <io.h>
#include <direct.h>
#include <sys/stat.h>
#define snprintf _snprintf
#define strdup _strdup
#define access _access
#define mkdir _mkdir
#define stat _stat
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

#ifdef __cplusplus
}
#endif

#endif