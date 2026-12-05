//===-- rung4_main.c - rung 4 driver: the reference compiler's copy, and the calls across ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
#define PFX(n) d_##n
#define OTHER(n) t_##n
#include "rung4_funcs.h"

unsigned t_c_args(unsigned seed, int which);
unsigned t_c_rets(unsigned seed, int which);
unsigned t_c_ptr(w3fn f, unsigned seed);
unsigned t_a_ptr(struct W3 s, int k, struct W2 t);

int main(void) {
  static const unsigned seeds[3] = {0x1234567u, 0xdeadbeefu, 0x0badc0deu};
  int i, s;
  for (s = 0; s < 3; s++) {
    for (i = 0; i < 22; i++) {
      // The copy under test calls the reference copy, then the reverse.
      report(0x6000 + s * 0x100 + i, t_c_args(seeds[s], i));
      report(0x6080 + s * 0x100 + i, d_c_args(seeds[s], i));
    }
    for (i = 0; i < 15; i++) {
      report(0x6800 + s * 0x100 + i, t_c_rets(seeds[s], i));
      report(0x6880 + s * 0x100 + i, d_c_rets(seeds[s], i));
    }
    report(0x6f00 + s, t_c_ptr(d_a_ptr, seeds[s]));
    report(0x6f10 + s, d_c_ptr(t_a_ptr, seeds[s]));
  }
  return 0;
}
