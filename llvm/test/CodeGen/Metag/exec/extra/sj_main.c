//===-- sj_main.c - driver for sj.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int sj_keep(int a, int b);
int sj_deep(int n);
int sj_vla(int n);
int sj_loop(int n);
int sj_value(int n);
int ext(int x) { return x * 2654435 + 12345; }
/* Callee-saved registers of the driver, live across every call. */
int main(void) {
  int k1 = ext(1), k2 = ext(2), k3 = ext(3), k4 = ext(4), k5 = ext(5), k6 = ext(6);
  report(1, sj_keep(3, 4));
  report(2, sj_keep(0, 4));
  report(3, sj_deep(5));
  report(4, sj_vla(37));
  report(5, sj_loop(3));
  report(6, sj_value(2));
  report(7, sj_value(0));
  report(8, k1 ^ k2 * 3 ^ k3 * 5 ^ k4 * 7 ^ k5 * 11 ^ k6 * 13);
  return 0;
}
