// report.c: GIVEN code (see fscheck.h): print the checker's lines.
#include <stdarg.h>
#include <stdio.h>
#include "fscheck.h"

int nproblems;
int norphans;

void problem(const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
  printf("\n");
  nproblems++;
}

void orphan(const char *fmt, ...)
{
  va_list ap;
  printf("orphan: ");
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
  printf("\n");
  norphans++;
}

void note(const char *fmt, ...)
{
  va_list ap;
  printf("note: ");
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
  printf("\n");
}

const char *type_name(int type)
{
  switch (type) {
  case T_DIR:
    return "directory";
  case T_FILE:
    return "file";
  case T_DEVICE:
    return "device";
  }
  return "inode of an unknown type";
}
