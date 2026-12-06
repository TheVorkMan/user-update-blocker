/* vsnprintf, cut down to what the payload prints: %s, %c, %d, %i, %u and %%.
 *
 * Widths, flags, precision and the long modifiers are not here on purpose: the
 * only values printed are an int, an unsigned and a string, and the paths are
 * joined by the walk itself. A conversion this does not know is copied as it
 * was written, so a stray %x shows up in the klog instead of disappearing.
 *
 * The return value is the length the text would have had, as snprintf
 * promises, so a caller can still detect truncation.
 */
#include <stdarg.h>
#include <stddef.h>

struct output {
  char *buf;
  size_t size;
  size_t len;
};

static void put(struct output *out, char c)
{
  if (out->len + 1 < out->size) out->buf[out->len] = c;
  out->len++;
}

static void put_text(struct output *out, const char *text, size_t len)
{
  size_t i;

  for (i = 0; i < len; i++) put(out, text[i]);
}

static size_t text_length(const char *text)
{
  size_t len = 0;

  while (text[len] != '\0') len++;

  return len;
}

static void put_decimal(struct output *out, unsigned value)
{
  char digits[10];
  size_t count = 0;

  do {
    digits[count++] = (char)('0' + value % 10);
    value /= 10;
  } while (value != 0);

  while (count > 0) put(out, digits[--count]);
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list args)
{
  struct output out = { buf, size, 0 };

  while (*fmt != '\0') {
    char conversion;

    if (*fmt != '%') {
      put(&out, *fmt++);
      continue;
    }

    conversion = *++fmt;
    fmt++;

    switch (conversion) {
      case '%':
        put(&out, '%');
        break;
      case 'c':
        put(&out, (char)va_arg(args, int));
        break;
      case 's': {
        const char *text = va_arg(args, const char *);

        if (text == NULL) text = "(null)";
        put_text(&out, text, text_length(text));
        break;
      }
      case 'd':
      case 'i': {
        int value = va_arg(args, int);

        if (value < 0) {
          put(&out, '-');
          put_decimal(&out, (unsigned)(-(value + 1)) + 1u);
        } else {
          put_decimal(&out, (unsigned)value);
        }
        break;
      }
      case 'u':
        put_decimal(&out, va_arg(args, unsigned));
        break;
      case '\0':
        put(&out, '%');
        fmt--; /* the end of the format string is where this stops */
        break;
      default:
        put(&out, '%');
        put(&out, conversion);
        break;
    }
  }

  if (out.size > 0) out.buf[out.len < out.size ? out.len : out.size - 1] = '\0';

  return (int)out.len;
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
  va_list args;
  int len;

  va_start(args, fmt);
  len = vsnprintf(buf, size, fmt, args);
  va_end(args);

  return len;
}
