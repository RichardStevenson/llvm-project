//===-- rung1_main.c - rung 1: driver ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Always built with the reference compiler.  Reports one checksum per
// function over a fixed set of inputs.
//
//===----------------------------------------------------------------------===//

#include "harness.h"

typedef unsigned (*fn2)(unsigned, unsigned);

#define DECL(f) unsigned f(unsigned, unsigned);
#define LIST(X)                                                                \
  X(l_add) X(l_sub) X(l_and) X(l_or) X(l_xor) X(l_not) X(l_neg) X(l_mul)       \
  X(l_mulc) X(l_shl) X(l_shr) X(l_sar) X(l_shc) X(l_rotl) X(l_big) X(l_imm16)  \
  X(l_immneg) X(l_andffff) X(l_orhi) X(l_small) X(l_eq) X(l_ne) X(l_lts)       \
  X(l_les) X(l_gts) X(l_ges) X(l_ltu) X(l_leu) X(l_gtu) X(l_geu) X(l_cmpc)     \
  X(l_maxs) X(l_minu) X(l_abs) X(l_sel) X(l_chain) X(l_switch) X(l_sext8)      \
  X(l_sext16) X(l_zext8) X(l_zext16) X(l_sum) X(l_gcd) X(l_popcount) X(l_clz)  \
  X(l_fib) X(l_isqrt) X(l_collatz) X(l_nested)
LIST(DECL)
unsigned l_six(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
unsigned l_three(unsigned, unsigned, unsigned);

#define ENTRY(f) f,
static const fn2 fns[] = {LIST(ENTRY)};

static const unsigned vals[] = {
    0u,          1u,          2u,          3u,          7u,
    9u,          10u,         31u,         32u,         255u,
    256u,        999u,        1000u,       32767u,      32768u,
    65534u,      65535u,      65536u,      0x7fffffffu, 0x80000000u,
    0x80000001u, 0xfffffffdu, 0xfffffffeu, 0xffffffffu, 0x12345678u,
    0xdeadbeefu, 0x0000abcdu, 0xabcd0000u, 0x55555555u, 0xaaaaaaaau};
#define NVALS (sizeof(vals) / sizeof(vals[0]))

static unsigned mix(unsigned h, unsigned v) {
  h ^= v;
  h = (h << 5) | (h >> 27);
  return h * 0x01000193u + 0x9e3779b9u;
}

int main(void) {
  unsigned f, i, j, h;
  for (f = 0; f < sizeof(fns) / sizeof(fns[0]); f++) {
    h = 0;
    for (i = 0; i < NVALS; i++)
      for (j = 0; j < NVALS; j++)
        h = mix(h, fns[f](vals[i], vals[j]));
    report(0x1000 + f, h);
  }
  h = 0;
  for (i = 0; i + 5 < NVALS; i++)
    h = mix(h, l_six(vals[i], vals[i + 1], vals[i + 2], vals[i + 3],
                     vals[i + 4], vals[i + 5]));
  report(0x1100, h);
  h = 0;
  for (i = 0; i + 2 < NVALS; i++)
    h = mix(h, l_three(vals[i], vals[i + 1], vals[i + 2]));
  report(0x1101, h);
  return 0;
}
