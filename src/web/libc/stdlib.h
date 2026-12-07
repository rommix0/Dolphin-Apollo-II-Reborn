#ifndef WEB_STDLIB_H
#define WEB_STDLIB_H
/* the part of stdlib.h the product uses; libc.c */
#include <stddef.h>
void *malloc(size_t n);
void *realloc(void *p, size_t n);
void free(void *p);
_Noreturn void abort(void);
static inline int abs(int x) { return x < 0 ? -x : x; }
#endif
