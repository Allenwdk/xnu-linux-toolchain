#ifndef _COMPAT_MACH_MACHINE_H
#define _COMPAT_MACH_MACHINE_H
/* The small part of the host SDK's <mach/machine.h> the build tools use. */
#include <stdint.h>
typedef int cpu_type_t;
typedef int cpu_subtype_t;
typedef int cpu_threadtype_t;
#ifndef CPU_ARCH_ABI64
#define CPU_ARCH_ABI64 0x01000000
#endif
#define CPU_TYPE_X86 7
#define CPU_TYPE_X86_64 (CPU_TYPE_X86 | CPU_ARCH_ABI64)
#define CPU_SUBTYPE_X86_64_ALL 3
#define CPU_SUBTYPE_X86_64_H 8
#define CPU_TYPE_ARM 12
#define CPU_TYPE_ARM64 (CPU_TYPE_ARM | CPU_ARCH_ABI64)
#define CPU_SUBTYPE_ARM64_ALL 0
#define CPU_SUBTYPE_ARM64_E 2
#ifndef boolean_t
typedef int boolean_t;
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif
