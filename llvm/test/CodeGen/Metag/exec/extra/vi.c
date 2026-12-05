//===-- vi.c - the va_arg instruction: the C that vi.ll is written from ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include <stdarg.h>
long long vi(int n, ...) {
  va_list ap;
  long long s = 0;
  int i;
  va_start(ap, n);
  for (i = 0; i < n; i++) {
    union { double d; long long l; } u;
    s += va_arg(ap, int);
    s ^= va_arg(ap, long long);
    u.d = va_arg(ap, double);
    s += u.l;
    s += *va_arg(ap, int *);
  }
  va_end(ap);
  return s;
}
