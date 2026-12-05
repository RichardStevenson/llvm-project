//===-- rung5_main.c - rung 5 driver: the reference compiler's copy, and the calls across ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
#define PFX(n) d_##n
#define OTHER(n) t_##n
#include "rung5_funcs.h"

unsigned t_c_var(unsigned seed, int which);

int main(void) {
  static const unsigned seeds[3] = {0x1234567u, 0xdeadbeefu, 0x0badc0deu};
  int i, s;
  for (s = 0; s < 3; s++)
    for (i = 0; i < 35; i++) {
      // The copy under test calls the reference copy, then the reverse.
      report(0x7000 + s * 0x100 + i, t_c_var(seeds[s], i));
      report(0x7080 + s * 0x100 + i, d_c_var(seeds[s], i));
    }
  return 0;
}
