#ifndef _COMPAT_LIBC_H
#define _COMPAT_LIBC_H
/* macOS <libc.h> for Linux-hosted XNU build tools. */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <err.h>
#include <sys/types.h>
#include <sys/stat.h>
typedef uintptr_t vm_offset_t;
typedef uintptr_t vm_size_t;
const char *getprogname(void);
#endif
