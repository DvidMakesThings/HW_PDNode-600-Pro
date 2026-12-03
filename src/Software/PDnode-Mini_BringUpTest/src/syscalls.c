/**
 * @file    syscalls.c
 * @brief   Minimal newlib system call stubs (no file I/O in this firmware).
 */
#include <errno.h>
#include <sys/stat.h>

int _close(int fd)
{
  (void)fd;
  errno = EBADF;
  return -1;
}

int _lseek(int fd, int ptr, int dir)
{
  (void)fd;
  (void)ptr;
  (void)dir;
  errno = ESPIPE;
  return -1;
}

int _read(int fd, char *ptr, int len)
{
  (void)fd;
  (void)ptr;
  (void)len;
  errno = EBADF;
  return -1;
}

int _write(int fd, const char *ptr, int len)
{
  (void)fd;
  (void)ptr;
  (void)len;
  errno = EBADF;
  return -1;
}

int _fstat(int fd, struct stat *st)
{
  (void)fd;
  st->st_mode = S_IFCHR;
  return 0;
}

int _isatty(int fd)
{
  (void)fd;
  return 1;
}
