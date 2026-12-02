#define _GNU_SOURCE
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
/*
 * Host-side Mach-O helpers that libSystem would provide on macOS.  The XNU
 * build tools only need them when the target byte order differs from the
 * host; for the arm64 iOS kernel every architecture involved is little-endian,
 * so the little-endian path is the one that matters.
 */
#include <stdint.h>
#include "mach_o_abi.h"
#include <mach-o/nlist.h>

static const NXArchInfo local_arch = {
	"arm64",
	CPU_TYPE_ARM64,
	CPU_SUBTYPE_ARM64_ALL,
	NX_LittleEndian,
	"arm64"
};

const NXArchInfo *
NXGetLocalArchInfo(void)
{
	return &local_arch;
}

#define SWAP32(x) ((uint32_t)__builtin_bswap32((uint32_t)(x)))
#define SWAP64(x) ((uint64_t)__builtin_bswap64((uint64_t)(x)))

void
swap_mach_header(struct mach_header *mh, enum NXByteOrder order)
{
	if (order == NX_LittleEndian) {
		return;
	}
	mh->magic = SWAP32(mh->magic);
	mh->cputype = SWAP32(mh->cputype);
	mh->cpusubtype = SWAP32(mh->cpusubtype);
	mh->filetype = SWAP32(mh->filetype);
	mh->ncmds = SWAP32(mh->ncmds);
	mh->sizeofcmds = SWAP32(mh->sizeofcmds);
	mh->flags = SWAP32(mh->flags);
}

void
swap_mach_header_64(struct mach_header_64 *mh, enum NXByteOrder order)
{
	if (order == NX_LittleEndian) {
		return;
	}
	mh->magic = SWAP32(mh->magic);
	mh->cputype = SWAP32(mh->cputype);
	mh->cpusubtype = SWAP32(mh->cpusubtype);
	mh->filetype = SWAP32(mh->filetype);
	mh->ncmds = SWAP32(mh->ncmds);
	mh->sizeofcmds = SWAP32(mh->sizeofcmds);
	mh->flags = SWAP32(mh->flags);
	mh->reserved = SWAP32(mh->reserved);
}

void
swap_segment_command(struct segment_command *sg, enum NXByteOrder order)
{
	if (order == NX_LittleEndian) {
		return;
	}
	sg->cmd = SWAP32(sg->cmd);
	sg->cmdsize = SWAP32(sg->cmdsize);
	sg->vmaddr = SWAP32(sg->vmaddr);
	sg->vmsize = SWAP32(sg->vmsize);
	sg->fileoff = SWAP32(sg->fileoff);
	sg->filesize = SWAP32(sg->filesize);
	sg->maxprot = SWAP32(sg->maxprot);
	sg->initprot = SWAP32(sg->initprot);
	sg->nsects = SWAP32(sg->nsects);
	sg->flags = SWAP32(sg->flags);
}

void
swap_segment_command_64(struct segment_command_64 *sg, enum NXByteOrder order)
{
	if (order == NX_LittleEndian) {
		return;
	}
	sg->cmd = SWAP32(sg->cmd);
	sg->cmdsize = SWAP32(sg->cmdsize);
	sg->vmaddr = SWAP64(sg->vmaddr);
	sg->vmsize = SWAP64(sg->vmsize);
	sg->fileoff = SWAP64(sg->fileoff);
	sg->filesize = SWAP64(sg->filesize);
	sg->maxprot = SWAP32(sg->maxprot);
	sg->initprot = SWAP32(sg->initprot);
	sg->nsects = SWAP32(sg->nsects);
	sg->flags = SWAP32(sg->flags);
}

void
swap_symtab_command(struct symtab_command *st, enum NXByteOrder order)
{
	if (order == NX_LittleEndian) {
		return;
	}
	st->cmd = SWAP32(st->cmd);
	st->cmdsize = SWAP32(st->cmdsize);
	st->symoff = SWAP32(st->symoff);
	st->nsyms = SWAP32(st->nsyms);
	st->stroff = SWAP32(st->stroff);
	st->strsize = SWAP32(st->strsize);
}

void
swap_uuid_command(struct uuid_command *uc, enum NXByteOrder order)
{
	(void)uc;
	(void)order;
}

void
swap_nlist(struct nlist *symbols, uint32_t nsymbols, enum NXByteOrder order)
{
	uint32_t i;

	if (order == NX_LittleEndian) {
		return;
	}
	for (i = 0; i < nsymbols; i++) {
		symbols[i].n_un.n_strx = SWAP32(symbols[i].n_un.n_strx);
		symbols[i].n_desc = (int16_t)__builtin_bswap16((uint16_t)symbols[i].n_desc);
		symbols[i].n_value = SWAP32(symbols[i].n_value);
	}
}

void
swap_nlist_64(struct nlist_64 *symbols, uint32_t nsymbols, enum NXByteOrder order)
{
	uint32_t i;

	if (order == NX_LittleEndian) {
		return;
	}
	for (i = 0; i < nsymbols; i++) {
		symbols[i].n_un.n_strx = SWAP32(symbols[i].n_un.n_strx);
		symbols[i].n_desc = (uint16_t)__builtin_bswap16(symbols[i].n_desc);
		symbols[i].n_value = SWAP64(symbols[i].n_value);
	}
}

const char *
getprogname(void)
{
	return program_invocation_short_name;
}

void *
setmode(const char *mode)
{
	char *end = NULL;
	unsigned long value;
	mode_t *set;

	if (mode == NULL) {
		return NULL;
	}
	value = strtoul(mode, &end, 8);
	if (end == mode) {
		return NULL;
	}
	set = malloc(sizeof(*set));
	if (set != NULL) {
		*set = (mode_t)value;
	}
	return set;
}

mode_t
getmode(const void *set, mode_t mode)
{
	if (set == NULL) {
		return mode;
	}
	return (mode & ~(mode_t)07777) | *(const mode_t *)set;
}
