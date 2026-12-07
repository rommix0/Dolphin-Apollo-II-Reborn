#ifndef WEB_MATH_H
#define WEB_MATH_H
/* the transcendental functions from JS Math (the page passes { Math } as imports); the rest are wasm instructions */
#define WEB_MATH(name) __attribute__((import_module("Math"), import_name(#name))) double name(double)
WEB_MATH(cos);
WEB_MATH(sin);
WEB_MATH(acos);
WEB_MATH(exp);
WEB_MATH(log10);
__attribute__((import_module("Math"), import_name("pow"))) double pow(double x, double y);
#undef WEB_MATH
static inline double sqrt(double x) { return __builtin_sqrt(x); }
static inline double floor(double x) { return __builtin_floor(x); }
static inline double fmin(double a, double b) { return b < a ? b : a; }   /* no NaN reaches them */
static inline double fmax(double a, double b) { return b > a ? b : a; }
static inline long lrint(double x) { return (long)__builtin_rint(x); }   /* round half to even, as the default mode */
static inline long lrintf(float x) { return (long)__builtin_rintf(x); }
static inline float sqrtf(float x) { return __builtin_sqrtf(x); }
static inline float cosf(float x) { return (float)cos(x); }
static inline float sinf(float x) { return (float)sin(x); }
static inline float expf(float x) { return (float)exp(x); }
static inline float powf(float x, float y) { return (float)pow(x, y); }
#endif
