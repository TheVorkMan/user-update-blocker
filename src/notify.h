/* The on-screen toast, which is the only thing a user sees of a run.
 *
 * The payload has no window, so libkernel's notification request is how it says
 * what it did: the counts, and whether anything was refused. A console that
 * cannot show a toast is not a reason to stop.
 */
#ifndef UG_NOTIFY_H
#define UG_NOTIFY_H

void ug_notify(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
