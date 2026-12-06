/* user-update-block: chflags(2) on /user/patch, or on the folders given at
 * build time.
 *
 * Two payloads are built from this file: with UG_MODE_LOCK the flags
 * UF_IMMUTABLE|UF_NOUNLINK go on, with UG_MODE_UNLOCK they are cleared. The
 * targets are one ';'-separated string compiled into the payload, because an
 * array of pointers would be a relocation a bin loader does not apply.
 */
#include <stddef.h>
#include <string.h>

#include "guard.h"
#include "notify.h"

#include <ps4/klog.h>

#ifndef UG_PATHS
#error "UG_PATHS must name at least one folder"
#endif

#if defined(UG_MODE_LOCK) && defined(UG_MODE_UNLOCK)
#error "one mode per build"
#elif defined(UG_MODE_LOCK)
#define UG_MODE UG_LOCK
#define UG_ACTION "lock"
#define UG_DONE "locked"
#elif defined(UG_MODE_UNLOCK)
#define UG_MODE UG_UNLOCK
#define UG_ACTION "unlock"
#define UG_DONE "unlocked"
#else
#error "UG_MODE_LOCK or UG_MODE_UNLOCK must be set"
#endif

#define UG_MAX_PATHS 8

/* Copies the next path in `*at` into `out`: 1 for a path, 0 at the end, -1 for
   a segment that does not fit. `*at` stops on the ';', which the next call
   skips. */
static int next_path(const char **at, char *out, size_t size)
{
  const char *start = *at;
  const char *end;
  size_t len;

  while (*start == ';') start++;
  if (*start == '\0') return 0;

  end = start;
  while (*end != '\0' && *end != ';') end++;
  *at = end;

  len = (size_t)(end - start);
  if (len >= size) return -1;

  memcpy(out, start, len);
  out[len] = '\0';
  return 1;
}

int main(void)
{
  const char *at = UG_PATHS;
  char path[UG_PATH_MAX];
  ug_stats total = { 0, 0, 0 };
  int walked = 0;
  int seen = 0;
  int got;

  klog_printf("user-update-block: %s\n", UG_ACTION);

  while ((got = next_path(&at, path, sizeof(path))) != 0) {
    ug_stats one = { 0, 0, 0 };
    int problem;

    if (got < 0) {
      klog_printf("user-update-block: a path in the build is too long\n");
      total.failed++;
      continue;
    }

    if (seen++ >= UG_MAX_PATHS) {
      klog_printf("user-update-block: more than %d targets, the rest skipped\n",
                  UG_MAX_PATHS);
      break;
    }

    problem = ug_walk(path, UG_MODE, &one);
    if (problem != 0) {
      klog_printf("user-update-block: %s: skipped (%d)\n", path, -problem);
      total.failed++;
      continue;
    }

    klog_printf("user-update-block: %s %s: %u folders, %u files, %u failed\n",
                UG_ACTION, path, one.dirs, one.files, one.failed);

    total.dirs += one.dirs;
    total.files += one.files;
    total.failed += one.failed;
    walked++;
  }

  if (walked == 0) {
    klog_printf("user-update-block: nothing to %s\n", UG_ACTION);
    ug_notify("nothing to %s: no target could be opened", UG_ACTION);
    return 1;
  }

  klog_printf("user-update-block: done: %u folders, %u files, %u failed\n",
              total.dirs, total.files, total.failed);

  if (total.failed > 0) {
    ug_notify("%s: %u folders, %u files, %u failed, see klog", UG_DONE,
              total.dirs, total.files, total.failed);
  } else {
    ug_notify("%s: %u folders, %u files", UG_DONE, total.dirs, total.files);
  }

  return total.failed == 0 ? 0 : 1;
}
