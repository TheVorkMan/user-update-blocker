/* The walk itself: chflags on each entry, then on the folder.
 *
 * Symlinks are skipped rather than flagged: chflags(2) follows them, and the
 * target of a link inside /user/patch is not this payload's business.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <ps4/klog.h>

#include "guard.h"

/* Patch folders are three or four levels deep; the limit is only there so a
   loop in a damaged tree cannot run the stack out. */
#define UG_MAX_DEPTH 8

/* A tree where every entry refuses the flags would otherwise fill the klog;
   the summary still carries the total. */
#define UG_LOG_LINES 8

struct listing {
  int fd;
  int len;
  int pos;
  unsigned char buf[4096] __attribute__((aligned(8)));
};

/* Counts one refused path and writes the first few of them to klog. */
static void fail_one(const char *path, const char *what, ug_stats *stats,
                     int error)
{
  stats->failed++;
  if (stats->failed > UG_LOG_LINES) return;

  if (error != 0) {
    klog_printf("user-update-block: %s: %s (%d)\n", path, what, error);
  } else {
    klog_printf("user-update-block: %s: %s\n", path, what);
  }
}

static int listing_open(struct listing *list, const char *path)
{
  list->fd = open(path, O_RDONLY | O_DIRECTORY);
  list->len = 0;
  list->pos = 0;

  return list->fd < 0 ? -1 : 0;
}

static void listing_close(struct listing *list)
{
  if (list->fd >= 0) close(list->fd);
  list->fd = -1;
}

/* The next record, or NULL at the end. "." and ".." are dropped here, so the
   walk only ever sees real names; d_name is not NUL-terminated, which is why
   the caller takes d_namlen as well. */
static struct dirent *listing_next(struct listing *list)
{
  for (;;) {
    struct dirent *entry;

    if (list->fd < 0) return NULL;

    if (list->pos >= list->len) {
      int got = getdents(list->fd, list->buf, sizeof(list->buf));

      if (got <= 0) return NULL;
      list->len = got;
      list->pos = 0;
    }

    entry = (struct dirent *)(void *)(list->buf + list->pos);

    if (entry->d_reclen == 0 || list->pos + (int)entry->d_reclen > list->len) {
      return NULL;
    }

    list->pos += entry->d_reclen;

    if (entry->d_namlen == 0) continue;
    if (entry->d_name[0] == '.' &&
        (entry->d_namlen == 1 ||
         (entry->d_namlen == 2 && entry->d_name[1] == '.'))) {
      continue;
    }

    return entry;
  }
}

/* A filesystem that reports DT_UNKNOWN: a folder opens with O_DIRECTORY, a
   symlink is refused with EMLINK (FreeBSD) or ELOOP, anything else is a file. */
static int entry_kind(const char *path)
{
  int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);

  if (fd >= 0) {
    close(fd);
    return 1;
  }

  return errno == EMLINK || errno == ELOOP ? -1 : 0;
}

/* `dir/name` in `out`; -1 when it does not fit, which drops a name that alone
   is longer than the buffer. */
static int join(char *out, size_t size, const char *dir, const char *name,
                size_t name_len)
{
  size_t dir_len = 0;

  while (dir[dir_len] != '\0') dir_len++;
  if (dir_len + 1 + name_len + 1 > size) return -1;

  memcpy(out, dir, dir_len);
  out[dir_len] = '/';
  memcpy(out + dir_len + 1, name, name_len);
  out[dir_len + 1 + name_len] = '\0';

  return 0;
}

/* Sets or clears the flags on one path and counts it as a folder or a file. */
static void flag_one(const char *path, unsigned flags, unsigned *count,
                     ug_stats *stats)
{
  if (chflags(path, flags) == 0) (*count)++;
  else fail_one(path, "chflags", stats, errno);
}

static int walk(const char *path, ug_mode mode, int depth, ug_stats *stats)
{
  unsigned flags = mode == UG_LOCK ? UG_LOCK_FLAGS : 0;
  struct listing list;
  char child[UG_PATH_MAX];
  struct dirent *entry;

  if (depth > UG_MAX_DEPTH) {
    fail_one(path, "deeper than the walk goes, skipped", stats, 0);
    return 0;
  }

  if (listing_open(&list, path) != 0) {
    int error = errno;

    /* The entries are out of reach, but the folder itself can still be flagged,
       which is better than leaving it as it is -- for clearing it can be the
       only thing that still works. A target that is not there is skipped with
       nothing to report; inside the tree this is one failure and the walk goes
       on. */
    if (depth == 0) {
      if (error != ENOENT && error != ENOTDIR) {
        flag_one(path, flags, &stats->dirs, stats);
      }
      return -error;
    }

    fail_one(path, "cannot be read", stats, error);
    flag_one(path, flags, &stats->dirs, stats);
    return 0;
  }

  /* Clearing goes top-down: the entries are reached only after the folder
     itself can be changed again. */
  if (mode == UG_UNLOCK) flag_one(path, flags, &stats->dirs, stats);

  while ((entry = listing_next(&list)) != NULL) {
    int kind;

    if (join(child, sizeof(child), path, entry->d_name, entry->d_namlen) != 0) {
      fail_one(path, "a path in it is too long", stats, 0);
      continue;
    }

    if (entry->d_type == DT_LNK) continue;

    if (entry->d_type == DT_DIR) {
      (void)walk(child, mode, depth + 1, stats);
      continue;
    }

    if (entry->d_type == DT_UNKNOWN) {
      kind = entry_kind(child);
      if (kind < 0) continue;
      if (kind > 0) {
        (void)walk(child, mode, depth + 1, stats);
        continue;
      }
    }

    flag_one(child, flags, &stats->files, stats);
  }

  listing_close(&list);

  /* Locking goes bottom-up: the folder is flagged once its entries are. */
  if (mode == UG_LOCK) flag_one(path, flags, &stats->dirs, stats);

  return 0;
}

int ug_walk(const char *path, ug_mode mode, ug_stats *stats)
{
  return walk(path, mode, 0, stats);
}
