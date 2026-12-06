/* The two string functions the payload calls. Written plainly: it is built with
   -ffreestanding, so the compiler does not turn these loops into calls to
   themselves. */
#include <stddef.h>
#include <string.h>

void *memcpy(void *dst, const void *src, size_t len)
{
  unsigned char *to = (unsigned char *)dst;
  const unsigned char *from = (const unsigned char *)src;
  size_t i;

  for (i = 0; i < len; i++) to[i] = from[i];

  return dst;
}

void *memset(void *dst, int value, size_t len)
{
  unsigned char *to = (unsigned char *)dst;
  size_t i;

  for (i = 0; i < len; i++) to[i] = (unsigned char)value;

  return dst;
}
