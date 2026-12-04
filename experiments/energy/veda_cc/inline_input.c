// Opt-in Linux link-time specialization. Both calls consume the next byte of
// the same stdio stream with identical EOF and buffering semantics.
#define _GNU_SOURCE
#include <stdio.h>
int sh_veda_getchar(void) __asm__("sh.veda.getchar.v1");
int sh_veda_getchar(void) { return getc_unlocked(stdin); }
