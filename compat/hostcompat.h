#ifndef _COMPAT_HOSTCOMPAT_H
#define _COMPAT_HOSTCOMPAT_H
/* BSD/libSystem calls XNU's host tools expect from macOS headers. */
#include <sys/types.h>

const char *getprogname(void);
void *setmode(const char *mode);
mode_t getmode(const void *set, mode_t mode);

#endif
