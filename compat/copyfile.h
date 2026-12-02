#ifndef _COMPAT_COPYFILE_H
#define _COMPAT_COPYFILE_H
/* The only copyfile operation XNU's installfile uses is COPYFILE_DATA. */
#include <unistd.h>
#include <errno.h>
#define COPYFILE_DATA 0
static inline int fcopyfile(int from, int to, void *state, int flags)
{
	char buf[65536];
	ssize_t n;
	(void)state;
	(void)flags;
	while ((n = read(from, buf, sizeof(buf))) > 0) {
		char *p = buf;
		while (n > 0) {
			ssize_t w = write(to, p, (size_t)n);
			if (w <= 0) {
				return -1;
			}
			p += w;
			n -= w;
		}
	}
	return n < 0 ? -1 : 0;
}
#endif
