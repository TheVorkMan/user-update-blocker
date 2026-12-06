/* The string functions the payload calls. */
#ifndef UG_STRING_H
#define UG_STRING_H

#include <stddef.h>

void *memcpy(void *dst, const void *src, size_t len);
void *memset(void *dst, int value, size_t len);

#endif
