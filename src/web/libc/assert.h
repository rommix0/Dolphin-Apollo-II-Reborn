#ifndef WEB_ASSERT_H
#define WEB_ASSERT_H
#include <stdlib.h>
#define assert(x) ((x) ? (void)0 : abort())
#endif
