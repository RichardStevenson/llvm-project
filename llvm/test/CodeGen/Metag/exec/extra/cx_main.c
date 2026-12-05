//===-- cx_main.c - driver for cx.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
struct E0 { };
_Complex float cf(_Complex float a, int k);
_Complex double cd(int k, _Complex double a);
_Complex int cn(_Complex int a, _Complex int b);
_Complex short cs(int k, _Complex short a);
struct E0 e0(int a, struct E0 e, int b, int *out);
int main(void) {
  union { _Complex float c; unsigned w[2]; } f;
  union { _Complex double c; unsigned w[4]; } d;
  _Complex int n, x, y;
  _Complex short s, t;
  struct E0 e;
  int o = 0;
  __real__ f.c = 1.5f; __imag__ f.c = -2.25f;
  f.c = cf(f.c, 3);
  report(1, f.w[0]); report(2, f.w[1]);
  __real__ d.c = 0.125; __imag__ d.c = 7.0;
  d.c = cd(5, d.c);
  report(3, d.w[0]); report(4, d.w[1]); report(5, d.w[2]); report(6, d.w[3]);
  __real__ x = 10; __imag__ x = 20; __real__ y = 3; __imag__ y = -4;
  n = cn(x, y);
  report(7, __real__ n); report(8, __imag__ n);
  __real__ t = 100; __imag__ t = -200;
  s = cs(7, t);
  report(9, (unsigned)__real__ s); report(10, (unsigned)__imag__ s);
  e = e0(3, e, 4, &o);
  report(11, o);
  return 0;
}
