/**
 * @file    report.c
 * @brief   Tiny formatter and report text buffer (no newlib printf / heap needed).
 */
#include "report.h"

#include <stdbool.h>

#include "CONFIG.h"

static char   s_report[CFG_REPORT_BUFFER_SIZE];
static size_t s_report_len;
static char   s_extra[CFG_REPORT_EXTRA_BUFFER_SIZE];
static size_t s_extra_len;
static bool   s_capturing;

typedef struct
{
  char  *buf;
  size_t size;
  size_t pos;
} fmt_out_t;

static void fmt_putc(fmt_out_t *out, char c)
{
  if ((out->pos + 1U) < out->size)
  {
    out->buf[out->pos] = c;
  }
  out->pos++;
}

static void fmt_put_padded(fmt_out_t *out, const char *s, size_t len, unsigned width, int left, char pad)
{
  size_t fill = (width > len) ? (width - len) : 0U;

  if (!left)
  {
    while (fill-- > 0U)
    {
      fmt_putc(out, pad);
    }
  }
  for (size_t i = 0; i < len; i++)
  {
    fmt_putc(out, s[i]);
  }
  if (left)
  {
    while (fill-- > 0U)
    {
      fmt_putc(out, ' ');
    }
  }
}

int fmt_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
  fmt_out_t out = { buf, size, 0U };

  while (*fmt != '\0')
  {
    if (*fmt != '%')
    {
      fmt_putc(&out, *fmt++);
      continue;
    }
    fmt++;

    int      left  = 0;
    char     pad   = ' ';
    unsigned width = 0U;

    for (;; fmt++)
    {
      if (*fmt == '-')
      {
        left = 1;
      }
      else if (*fmt == '0')
      {
        pad = '0';
      }
      else
      {
        break;
      }
    }
    while ((*fmt >= '0') && (*fmt <= '9'))
    {
      width = (width * 10U) + (unsigned)(*fmt++ - '0');
    }
    while (*fmt == 'l')
    {
      fmt++;
    }

    char        tmp[12];
    const char *s   = tmp;
    size_t      len = 0U;

    switch (*fmt)
    {
      case 'c':
        tmp[0] = (char)va_arg(ap, int);
        len    = 1U;
        break;
      case 's':
        s = va_arg(ap, const char *);
        if (s == NULL)
        {
          s = "(null)";
        }
        while (s[len] != '\0')
        {
          len++;
        }
        break;
      case 'd':
      case 'i':
      case 'u':
      case 'x':
      case 'X':
      {
        uint32_t    v;
        int         neg  = 0;
        unsigned    base = ((*fmt == 'x') || (*fmt == 'X')) ? 16U : 10U;
        const char *dig  = (*fmt == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";

        if ((*fmt == 'd') || (*fmt == 'i'))
        {
          int32_t sv = va_arg(ap, int32_t);
          neg        = (sv < 0);
          v          = neg ? (uint32_t)(-(sv + 1)) + 1U : (uint32_t)sv;
        }
        else
        {
          v = va_arg(ap, uint32_t);
        }

        char *p = &tmp[sizeof(tmp)];
        do
        {
          *--p = dig[v % base];
          v /= base;
        } while (v != 0U);

        if (neg)
        {
          if ((pad == '0') && (width > 0U))
          {
            fmt_putc(&out, '-');
            width--;
          }
          else
          {
            *--p = '-';
          }
        }
        s   = p;
        len = (size_t)(&tmp[sizeof(tmp)] - p);
        break;
      }
      case '%':
        tmp[0] = '%';
        len    = 1U;
        break;
      case '\0':
        fmt--;
        break;
      default:
        tmp[0] = '%';
        tmp[1] = *fmt;
        len    = 2U;
        break;
    }
    fmt_put_padded(&out, s, len, width, left, (*fmt == 's' || *fmt == 'c') ? ' ' : pad);
    fmt++;
  }

  if (size > 0U)
  {
    out.buf[(out.pos < size) ? out.pos : (size - 1U)] = '\0';
  }
  return (int)out.pos;
}

int fmt_snprintf(char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  int n = fmt_vsnprintf(buf, size, fmt, ap);
  va_end(ap);
  return n;
}

void report_clear(void)
{
  s_report_len = 0U;
  s_report[0]  = '\0';
  s_extra_len  = 0U;
  s_capturing  = false;
}

static void buf_vprintf(char *buf, size_t size, size_t *used, const char *fmt, va_list ap)
{
  size_t room = size - *used;
  if (room <= 1U)
  {
    return;
  }

  int n = fmt_vsnprintf(&buf[*used], room, fmt, ap);
  if (n > 0)
  {
    *used += ((size_t)n < room) ? (size_t)n : (room - 1U);
  }
}

void report_printf(const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  if (s_capturing)
  {
    buf_vprintf(s_extra, sizeof(s_extra), &s_extra_len, fmt, ap);
  }
  else
  {
    buf_vprintf(s_report, sizeof(s_report), &s_report_len, fmt, ap);
  }
  va_end(ap);
}

void report_capture_begin(void)
{
  s_extra_len = 0U;
  s_extra[0]  = '\0';
  s_capturing = true;
}

void report_capture_end(void)
{
  s_capturing = false;
}

void report_capture_flush(void)
{
  for (size_t i = 0; (i < s_extra_len) && ((s_report_len + 1U) < sizeof(s_report)); i++)
  {
    s_report[s_report_len++] = s_extra[i];
  }
  s_report[s_report_len] = '\0';
  s_extra_len            = 0U;
}

const char *report_text(void)
{
  return s_report;
}

size_t report_length(void)
{
  return s_report_len;
}
