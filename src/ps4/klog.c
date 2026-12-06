/* klog, which is where a payload's output is read: the same `syscall(0x259, 7,
 * ...)` the SDK's klog.h uses (crt/klog.c in ps4-payload-dev/sdk). The text is
 * expected to start with a syslog priority marker; the other payloads write
 * "<118>".
 */
#include <ps4/klog.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "syscall.h"

#define KLOG_MARKER "<118>"
#define KLOG_LINE 512

int klog_printf(const char *fmt, ...)
{
  char line[KLOG_LINE];
  size_t marker = sizeof(KLOG_MARKER) - 1;
  va_list args;

  memcpy(line, KLOG_MARKER, marker);

  va_start(args, fmt);
  vsnprintf(line + marker, sizeof(line) - marker, fmt, args);
  va_end(args);

  return (int)ug_syscall(UG_SYS_klog, 7, (long)line, 0, 0, 0, 0);
}
