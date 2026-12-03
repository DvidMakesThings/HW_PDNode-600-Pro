/**
 * @file    report.h
 * @brief   Test result bookkeeping and text report generation.
 */
#ifndef REPORT_H
#define REPORT_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
  TEST_SKIP = 0,
  TEST_PASS,
  TEST_FAIL,
} test_status_t;

#define TEST_DETAIL_LEN 112U

typedef struct
{
  const char   *name;
  test_status_t status;
  char          detail[TEST_DETAIL_LEN];
} test_result_t;

/* Minimal vsnprintf: %% %c %s %d %i %u %x %X, flags '0' '-', width, 'l' accepted. */
int fmt_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
int fmt_snprintf(char *buf, size_t size, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

void        report_clear(void);
void        report_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
const char *report_text(void);
size_t      report_length(void);

/* Divert report_printf() into a side buffer (begin/end), then append it to the report (flush). */
void report_capture_begin(void);
void report_capture_end(void);
void report_capture_flush(void);

#endif /* REPORT_H */
