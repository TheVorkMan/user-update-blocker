/* The open(2) flags, with FreeBSD's values -- the console's open() takes these
   numbers, not Linux's, and the difference (O_CREAT is 0x200, not 0x40) is the
   kind that writes into the wrong place instead of failing. */
#ifndef UG_FCNTL_H
#define UG_FCNTL_H

#define O_RDONLY 0x000000
#define O_DIRECTORY 0x020000
#define O_NOFOLLOW 0x000100

int open(const char *path, int flags);

#endif
