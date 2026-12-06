/* A toast through libkernel's sceKernelSendNotificationRequest.
 *
 * The request is what every payload sends: an unused 45-byte prefix, then the
 * text. The call is resolved by name from libkernel first, then from the module
 * the payload runs in, and the run goes on without it if neither has it.
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <ps4/klog.h>

#include "notify.h"
#include "ps4/syscall.h"

#define NOTIFY_DEVICE 0
#define NOTIFY_PREFIX "user-update-block: "

typedef struct {
  char unused[45];
  char text[3075];
} notify_request;

typedef int (*notify_function)(int device, notify_request *request, size_t size,
                               int blocking);

static notify_function send_notification;
static int resolved = 0;

static notify_function resolve(void)
{
  notify_function found;

  found = (notify_function)ug_resolve(UG_HANDLE_LIBKERNEL,
                                      "sceKernelSendNotificationRequest");
  if (found != NULL) return found;

  return (notify_function)ug_resolve(UG_HANDLE_SELF,
                                     "sceKernelSendNotificationRequest");
}

void ug_notify(const char *fmt, ...)
{
  notify_request request;
  size_t prefix = sizeof(NOTIFY_PREFIX) - 1;
  va_list args;

  if (!resolved) {
    send_notification = resolve();
    resolved = 1;
    if (send_notification == NULL) {
      klog_printf("user-update-block: no sceKernelSendNotificationRequest\n");
    }
  }

  if (send_notification == NULL) return;

  memset(&request, 0, sizeof(request));
  memcpy(request.text, NOTIFY_PREFIX, prefix);

  va_start(args, fmt);
  vsnprintf(request.text + prefix, sizeof(request.text) - prefix, fmt, args);
  va_end(args);

  if (send_notification(NOTIFY_DEVICE, &request, sizeof(request), 0) != 0) {
    klog_printf("user-update-block: toast refused: %s\n", request.text);
  }
}
