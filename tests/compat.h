/* stpcpy, que no trae la libreria de C de Windows */
#include <string.h>
static inline char *pc_stpcpy(char *d, const char *s) { size_t n = strlen(s); memcpy(d, s, n + 1); return d + n; }
#define stpcpy pc_stpcpy
