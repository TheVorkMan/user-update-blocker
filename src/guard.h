/* chflags(2) over a folder tree, which is the whole of this payload.
 *
 * Locking is post-order (entries first, the folder last); clearing is pre-order
 * (the folder first, so its entries are reached while they can still be
 * changed). A folder that cannot be read is counted as one failure and the walk
 * goes on.
 */
#ifndef UG_GUARD_H
#define UG_GUARD_H

#define UG_PATH_MAX 1024

/* UF_IMMUTABLE|UF_NOUNLINK: the entry cannot be written, renamed or removed. */
#define UG_LOCK_FLAGS 0x12

typedef enum {
  UG_LOCK,
  UG_UNLOCK
} ug_mode;

typedef struct {
  unsigned dirs;
  unsigned files;
  unsigned failed;
} ug_stats;

/* Sets or clears UG_LOCK_FLAGS on every entry under `path`, then on `path`
   itself. Returns 0, or -errno when the target itself cannot be read. */
int ug_walk(const char *path, ug_mode mode, ug_stats *stats);

#endif
