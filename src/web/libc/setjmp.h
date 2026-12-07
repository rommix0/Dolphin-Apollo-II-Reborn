#ifndef WEB_SETJMP_H
#define WEB_SETJMP_H
/* clang's wasm SjLj (-mllvm -wasm-enable-sjlj) turns these calls into __wasm_setjmp and friends (libc.c); the buffer
   holds libc.c's jmp_state */
#include <stddef.h>   /* NULL, which the product expects with it */
typedef unsigned long long jmp_buf[4];
int setjmp(jmp_buf env) __attribute__((returns_twice));
_Noreturn void longjmp(jmp_buf env, int val);
#endif
