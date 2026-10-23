/*
 * Mach-O ABI declarations for hostcompat.
 *
 * hostcompat.c is a host (Linux) library, but it swaps fields of Mach-O
 * structures whose layout is target ABI. Pulling cctools' mach-o/loader.h
 * drags in Apple SDK headers -- mach/machine/vm_types.h dispatches to
 * mach/<host-arch>/vm_types.h, which a Linux host does not have -- so the few
 * structures needed are declared here instead.
 *
 * Field order and widths are copied verbatim from cctools'
 * include/mach-o/loader.h and include/mach-o/arch.h; the static assertions
 * below pin the sizes so a layout change is caught at compile time rather
 * than producing silently mis-swapped files.
 */
#ifndef _XNU_LINUX_MACH_O_ABI_H_
#define _XNU_LINUX_MACH_O_ABI_H_

#include <stdint.h>

typedef enum NXByteOrder {
	NX_UnknownByteOrder,
	NX_LittleEndian,
	NX_BigEndian
} NXByteOrder;

typedef int integer_t;
typedef unsigned int natural_t;

typedef struct {
	const char *name;
	uint32_t cputype;
	uint32_t cpusubtype;
	NXByteOrder byteorder;
	const char *description;
} NXArchInfo;

struct mach_header {
	uint32_t magic;
	int32_t cputype;
	int32_t cpusubtype;
	uint32_t filetype;
	uint32_t ncmds;
	uint32_t sizeofcmds;
	uint32_t flags;
};

struct mach_header_64 {
	uint32_t magic;
	int32_t cputype;
	int32_t cpusubtype;
	uint32_t filetype;
	uint32_t ncmds;
	uint32_t sizeofcmds;
	uint32_t flags;
	uint32_t reserved;
};

struct segment_command {
	uint32_t cmd;
	uint32_t cmdsize;
	char segname[16];
	uint32_t vmaddr;
	uint32_t vmsize;
	uint32_t fileoff;
	uint32_t filesize;
	int32_t maxprot;
	int32_t initprot;
	uint32_t nsects;
	uint32_t flags;
};

struct segment_command_64 {
	uint32_t cmd;
	uint32_t cmdsize;
	char segname[16];
	uint64_t vmaddr;
	uint64_t vmsize;
	uint64_t fileoff;
	uint64_t filesize;
	int32_t maxprot;
	int32_t initprot;
	uint32_t nsects;
	uint32_t flags;
};

struct symtab_command {
	uint32_t cmd;
	uint32_t cmdsize;
	uint32_t symoff;
	uint32_t nsyms;
	uint32_t stroff;
	uint32_t strsize;
};

struct uuid_command {
	uint32_t cmd;
	uint32_t cmdsize;
	uint8_t uuid[16];
};

_Static_assert(sizeof(struct mach_header) == 28, "mach_header layout changed");
_Static_assert(sizeof(struct mach_header_64) == 32, "mach_header_64 layout changed");
_Static_assert(sizeof(struct segment_command) == 56, "segment_command layout changed");
_Static_assert(sizeof(struct segment_command_64) == 72, "segment_command_64 layout changed");
_Static_assert(sizeof(struct symtab_command) == 24, "symtab_command layout changed");
_Static_assert(sizeof(struct uuid_command) == 24, "uuid_command layout changed");
_Static_assert(sizeof(NXArchInfo) == 32 || sizeof(NXArchInfo) == 48,
	"NXArchInfo layout changed");

/* from mach/machine.h */
#define CPU_TYPE_ARM64 ((integer_t)0x0100000c)
#define CPU_SUBTYPE_ARM64_ALL ((integer_t)0)

#endif /* _XNU_LINUX_MACH_O_ABI_H_ */
