#ifndef WEB_STDIO_H
#define WEB_STDIO_H
/* snprintf knows %s and %d (libc.c); fprintf prints nothing: the page reports faults by status */
#include <stdarg.h>
#include <stddef.h>
typedef struct web_file FILE;
#define stderr ((FILE *)0)
#define stdout ((FILE *)0)
int vsnprintf(char *restrict buf, size_t size, const char *restrict fmt, va_list ap);
int snprintf(char *restrict buf, size_t size, const char *restrict fmt, ...);
static inline int fprintf(FILE *f, const char *fmt, ...) { (void)f; (void)fmt; return 0; }
#endif
