//===-- fp_main.c - driver for fp.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
float fmix(float a, float b); double dmix(double a, double b, int k); int f2i(float a); float i2f(int a);
int main(void) {
  union { float f; unsigned u; } x; union { double d; unsigned u[2]; } y;
  x.f = fmix(1.5f, -2.25f); report(1, x.u);
  y.d = dmix(3.25, 0.5, 7); report(2, y.u[0]); report(3, y.u[1]);
  report(4, f2i(2.375f)); x.f = i2f(77); report(5, x.u); return 0; }
