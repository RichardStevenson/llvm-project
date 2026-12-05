//===-- bench_main.c - rung 2: driver for an external file of kernels ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Always built with the reference compiler.  The kernels themselves are not
// part of this repository: run-exec.sh is given their path and builds them
// with both compilers.  Each kernel returns (or leaves behind) a checksum,
// which is reported with the timer ticks the call took.
//
//===----------------------------------------------------------------------===//

#include "harness.h"

unsigned k_empty(unsigned n);
unsigned k_mul32(unsigned n);
unsigned k_mul64(unsigned n);
unsigned k_mulhi(unsigned n);
unsigned k_div(unsigned n, unsigned (*div)(unsigned, unsigned));
unsigned k_div10(unsigned n);
unsigned k_shift(unsigned n);
unsigned k_add64(unsigned n);
unsigned k_branch(unsigned n);
unsigned k_call(unsigned n);
unsigned k_ldb(const unsigned char *p, unsigned n, unsigned passes);
unsigned k_stb(unsigned char *p, unsigned n, unsigned passes);
unsigned k_ldw(const unsigned *p, unsigned n, unsigned passes);
unsigned k_stw(unsigned *p, unsigned n, unsigned passes);
void *k_memcpy(void *d, const void *s, unsigned n);
void *k_memset(void *d, int c, unsigned n);
void k_copyw(unsigned *d, const unsigned *s, unsigned words);
void k_setw(unsigned *d, unsigned v, unsigned words);
unsigned k_fadd(unsigned n);
unsigned k_fmul(unsigned n);
unsigned k_fdiv(unsigned n);
unsigned k_dadd(unsigned n);
unsigned k_dmul(unsigned n);
unsigned k_mac(const int *x, const int *w, unsigned n, unsigned passes);
unsigned k_fir(const short *x, const short *h, short *y, unsigned taps,
               unsigned n);
void k_fill565(unsigned short *p, unsigned n, unsigned colour);
void k_blit565(unsigned short *d, const unsigned short *s, unsigned n);
unsigned k_crc32(unsigned c, const unsigned char *p, unsigned n,
                 unsigned *table);
unsigned k_mix(short *d, const short *a, const short *b, unsigned n);
unsigned k_sha256(const unsigned char *p, unsigned blocks);
unsigned k_mix2(short *d, const short *a, const short *b, unsigned n);
void k_fill565u(unsigned short *p, unsigned n, unsigned colour);
unsigned k_div10m(unsigned n);

#define WORDS 2048
static unsigned wa[WORDS], wb[WORDS];
static unsigned crc_table[256];

static unsigned udiv(unsigned a, unsigned b) { return a / b; }

static unsigned sum_words(const unsigned *p, unsigned n) {
  unsigned s = 0;
  while (n--)
    s = s * 31 + *p++;
  return s;
}

#define RUN(id, expr)                                                          \
  do {                                                                         \
    unsigned t0 = ticks(), r = (expr), t1 = ticks();                           \
    report(0x3000 + (id), r);                                                  \
    report(0x4000 + (id), t1 - t0);                                            \
  } while (0)

int main(void) {
  unsigned i, t0, t1;
  unsigned char *ba = (unsigned char *)wa, *bb = (unsigned char *)wb;
  short *sa = (short *)wa, *sb = (short *)wb;
  static short sc[2048];

  /* Calibration: spin(n) runs 3n+1 instructions. */
  t0 = ticks();
  spin(1000000);
  t1 = ticks();
  report(0x4f01, t1 - t0);
  t0 = ticks();
  spin(4000000);
  t1 = ticks();
  report(0x4f04, t1 - t0);

  for (i = 0; i < WORDS; i++) {
    wa[i] = i * 2654435761u + 12345;
    wb[i] = ~i * 40503u;
  }

  RUN(0, k_empty(200000));
  RUN(1, k_mul32(200000));
  RUN(2, k_mul64(20000));
  RUN(3, k_mulhi(50000));
  RUN(4, k_div(20000, udiv));
  RUN(5, k_div10(20000));
  RUN(6, k_shift(200000));
  RUN(7, k_add64(100000));
  RUN(8, k_branch(200000));
  RUN(9, k_call(100000));
  RUN(10, k_ldb(ba, 4096, 50));
  RUN(11, k_stb(bb, 4096, 50));
  RUN(12, k_ldw(wa, WORDS, 100));
  RUN(13, k_stw(wb, WORDS, 100));
  RUN(14, (k_memcpy(bb, ba, 8000), sum_words(wb, 2000)));
  RUN(15, (k_memset(bb + 3, 0x5a, 7001), sum_words(wb, 2000)));
  RUN(16, (k_copyw(wb, wa, 2047), sum_words(wb, WORDS)));
  RUN(17, (k_setw(wb + 1, 0xfeedf00d, 2043), sum_words(wb, WORDS)));
  RUN(18, k_fadd(3000));
  RUN(19, k_fmul(3000));
  RUN(20, k_fdiv(1000));
  RUN(21, k_dadd(2000));
  RUN(22, k_dmul(1000));
  for (i = 0; i < WORDS; i++)
    wb[i] = (i * 0x9e3779b1u) ^ 0x13572468u;
  RUN(23, k_mac((const int *)wa, (const int *)wb, 1024, 20));
  RUN(24, k_fir(sa, sb, sc, 32, 1500));
  RUN(25, (k_fill565((unsigned short *)sc, 2048, 0xf81f),
           sum_words((const unsigned *)sc, 1024)));
  RUN(26, (k_blit565((unsigned short *)sc, (const unsigned short *)sa, 2047),
           sum_words((const unsigned *)sc, 1024)));
  RUN(27, k_crc32(0, ba, 8192, crc_table));
  RUN(28, k_mix(sc, sa, sb, 2048));
  RUN(29, k_sha256(ba, 100));
  RUN(30, k_mix2(sc, sa, sb, 2048));
  RUN(31, (k_fill565u((unsigned short *)sc, 2045, 0x07e0),
           sum_words((const unsigned *)sc, 1024)));
  RUN(32, k_div10m(100000));
  return 0;
}
