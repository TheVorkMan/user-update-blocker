/* errno the way FreeBSD spells it: a function, so a system call stub can set
   the caller's value without a global the linker would have to relocate. */
#ifndef UG_ERRNO_H
#define UG_ERRNO_H

int *__error(void);
#define errno (*__error())

/* The ones the walk compares: a target that is not there, a name that is not a
   folder, and a symlink refused by O_NOFOLLOW, which comes back as EMLINK on
   FreeBSD 9 and ELOOP on later kernels. */
#define ENOENT 2
#define ENOTDIR 20
#define EMLINK 31
#define ELOOP 62

#endif
