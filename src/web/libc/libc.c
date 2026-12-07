/* The C library apollo2_web.c needs, freestanding: a bump allocator, string functions, snprintf for %s and %d, and the
   runtime of clang's wasm SjLj. */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ponytail: free does nothing and web_heap_reset drops everything: each web_speak resets it, and nothing the product
   mallocs outlives a run (its long-lived state is static). A real allocator if that changes. */
extern unsigned char __heap_base;
static uintptr_t heap_top, last;

void web_heap_reset(void)
{
    heap_top = (uintptr_t)&__heap_base;
    last = 0;
}

/* p's block ends at end: grows the memory to hold it, false if it cannot */
static int reserve(uintptr_t end)
{
    uintptr_t have = __builtin_wasm_memory_size(0) * 65536u;
    return end <= have || __builtin_wasm_memory_grow(0, (end - have + 65535) / 65536) != (size_t)-1;
}

void *malloc(size_t n)
{
    if (!heap_top)
        web_heap_reset();
    uintptr_t p = (heap_top + 16 + 15) & ~(uintptr_t)15;   /* 16-aligned, with its size in the 16 bytes before */
    if (n > SIZE_MAX - p || !reserve(p + n))
        return NULL;
    ((size_t *)p)[-1] = n;
    heap_top = p + n;
    last = p;
    return (void *)p;
}

void *realloc(void *ptr, size_t n)
{
    if (!ptr)
        return malloc(n);
    uintptr_t p = (uintptr_t)ptr;
    size_t old = ((size_t *)p)[-1];
    if (p == last) {   /* the newest block grows in place */
        if (n > SIZE_MAX - p || !reserve(p + n))
            return NULL;
        ((size_t *)p)[-1] = n;
        heap_top = p + n;
        return ptr;
    }
    void *q = malloc(n);
    if (q)
        memcpy(q, ptr, old < n ? old : n);
    return q;
}

void free(void *p)
{
    (void)p;
}

_Noreturn void abort(void)
{
    __builtin_trap();
}

void *memcpy(void *restrict d, const void *restrict s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    while (n--)
        *a++ = *b++;
    return d;
}

void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    if (a < b)
        while (n--)
            *a++ = *b++;
    else
        while (n--)
            a[n] = b[n];
    return d;
}

void *memset(void *d, int c, size_t n)
{
    unsigned char *a = d;
    while (n--)
        *a++ = (unsigned char)c;
    return d;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n--; x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

size_t strlen(const char *s)
{
    const char *e = s;
    while (*e)
        e++;
    return (size_t)(e - s);
}

int strcmp(const char *a, const char *b)
{
    for (; *a && *a == *b; a++, b++)
        ;
    return (unsigned char)*a - (unsigned char)*b;
}

/* %s and %d, render_input's; any other conversion is copied as text, unconverted (only fw_data.c's messages for a
   data image that does not build use one) */
int vsnprintf(char *restrict buf, size_t size, const char *restrict fmt, va_list ap)
{
    size_t n = 0;
#define PUT(c) (n + 1 < size ? (void)(buf[n] = (c)) : (void)0, n++)
    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            PUT(*fmt);
        } else if (*++fmt == 's') {
            for (const char *s = va_arg(ap, const char *); *s; s++)
                PUT(*s);
        } else if (*fmt == 'd') {
            int v = va_arg(ap, int);
            unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
            char digits[10];
            int k = 0;
            do
                digits[k++] = (char)('0' + u % 10);
            while (u /= 10);
            if (v < 0)
                PUT('-');
            while (k)
                PUT(digits[--k]);
        } else {
            PUT('%');
            if (!*fmt)
                break;
            PUT(*fmt);
        }
    }
#undef PUT
    if (size)
        buf[n < size ? n : size - 1] = '\0';
    return (int)n;
}

int snprintf(char *restrict buf, size_t size, const char *restrict fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

/* clang's wasm SjLj runtime (LLVM's WebAssemblyLowerEmscriptenEHSjLj, as wasi-libc implements it): setjmp records
   the calling function's invocation and label in the jmp_buf, longjmp throws the C longjmp tag with (env, val). */
typedef struct {
    void *func_invocation_id;
    uint32_t label;
    struct {
        void *env;
        int val;
    } arg;
} jmp_state;

void __wasm_setjmp(void *env, uint32_t label, void *func_invocation_id)
{
    jmp_state *j = env;
    j->func_invocation_id = func_invocation_id;
    j->label = label;
}

uint32_t __wasm_setjmp_test(void *env, void *func_invocation_id)
{
    jmp_state *j = env;
    return j->func_invocation_id == func_invocation_id ? j->label : 0;
}

void __wasm_longjmp(void *env, int val)
{
    jmp_state *j = env;
    j->arg.env = env;
    j->arg.val = val ? val : 1;
    __builtin_wasm_throw(1, &j->arg);
}
