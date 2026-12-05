//===-- ia_main.c - driver for ia.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
int ia_reg(int a);
int ia_imm(int a);
int ia_mem(int *p);
int ia_local(int a);
int ia_inout(int a);
int ia_three(int a, int b);
int ia_barrier(const int *p, int n);
void ia_store(int *p, int v);
int main(void) {
  static int t[6] = {3, -1, 4, 1, -5, 9};
  int x = 0;
  report(1, ia_reg(37));
  report(2, ia_imm(-100));
  report(3, ia_mem(&t[2]));
  report(4, ia_local(1234));
  report(5, ia_inout(-7));
  report(6, ia_three(1000, 1));
  report(7, ia_barrier(t, 6));
  ia_store(&x, 0x5a5a);
  report(8, x);
  return 0;
}
