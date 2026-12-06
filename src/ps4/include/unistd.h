/* Closing a descriptor and ending the run, which is all the payload needs from
   here. */
#ifndef UG_UNISTD_H
#define UG_UNISTD_H

int close(int fd);

void _exit(int status) __attribute__((noreturn));

#endif
