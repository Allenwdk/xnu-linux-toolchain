#ifndef _COMPAT_MACH_MACH_INIT_H
#define _COMPAT_MACH_MACH_INIT_H
#include <stdint.h>
typedef uintptr_t vm_offset_t;
typedef uintptr_t vm_size_t;
typedef int mach_error_t;
#ifndef mach_vm_round_page
#define mach_vm_round_page(x) ((((uintptr_t)(x)) + 0xfff) & ~(uintptr_t)0xfff)
#endif
#endif
