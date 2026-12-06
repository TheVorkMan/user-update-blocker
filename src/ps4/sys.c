/* The file system, as the payload sees it.
 *
 * Each wrapper is one syscall and the usual translation: a negative result is
 * -errno, which becomes -1 with errno set. Only the calls this payload makes are
 * here: listing a folder, sealing its entries and ending the run.
 */
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>

#include "syscall.h"

static int fail_with(long rc)
{
  errno = (int)-rc;
  return -1;
}

int *__error(void)
{
  static int value;
  return &value;
}

void *ug_resolve(long handle, const char *name)
{
  void *found = NULL;

  if (ug_syscall(UG_SYS_dynlib_dlsym, handle, (long)name, (long)&found,
                 0, 0, 0) != 0) {
    return NULL;
  }

  return found;
}

int open(const char *path, int flags)
{
  long rc = ug_syscall(UG_SYS_open, (long)path, (long)flags, 0, 0, 0, 0);
  return rc < 0 ? fail_with(rc) : (int)rc;
}

int close(int fd)
{
  long rc = ug_syscall(UG_SYS_close, fd, 0, 0, 0, 0, 0);
  return rc < 0 ? fail_with(rc) : 0;
}

int chflags(const char *path, unsigned flags)
{
  long rc = ug_syscall(UG_SYS_chflags, (long)path, (long)flags, 0, 0, 0, 0);
  return rc < 0 ? fail_with(rc) : 0;
}

/* The kernel fills `buf` with whole struct dirent records; the return value is
   the number of bytes written, and 0 at the end of the directory. */
int getdents(int fd, void *buf, size_t count)
{
  long rc = ug_syscall(UG_SYS_getdents, fd, (long)buf, (long)count, 0, 0, 0);
  return rc < 0 ? fail_with(rc) : (int)rc;
}

/* Ending the process is the one thing that is better done the way the SDK does
   it: `_exit` from libkernel, then from the executable. The payload runs inside
   a process someone else created, and the raw exit syscall is not what the
   other payloads use when they stop. If neither resolves, the syscall is tried
   and then the payload simply stops here instead of returning into the loader. */
void _exit(int status)
{
  void (*stop)(int) = (void (*)(int))ug_resolve(UG_HANDLE_LIBKERNEL, "_exit");

  if (stop == NULL) stop = (void (*)(int))ug_resolve(UG_HANDLE_SELF, "_exit");
  if (stop != NULL) stop(status);

  for (;;) {
    ug_syscall(UG_SYS_exit, status, 0, 0, 0, 0, 0);
  }
}
