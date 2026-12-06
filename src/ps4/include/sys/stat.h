/* chflags(2): the payload never stats a file, it opens it or lists the
   folder. */
#ifndef UG_SYS_STAT_H
#define UG_SYS_STAT_H

int chflags(const char *path, unsigned flags);

#endif
