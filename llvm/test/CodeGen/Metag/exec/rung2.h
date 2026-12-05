//===-- rung2.h - rung 2: types shared by the test and its driver -*- C -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef METAG_EXEC_RUNG2_H
#define METAG_EXEC_RUNG2_H

/* Both compilers lay this out the same way: 24 bytes, no padding. */
struct rec {
  int a;
  short b;
  unsigned char c;
  signed char d;
  int e[4];
};

/* Larger than two words: returned through a hidden pointer. */
struct triple {
  unsigned x, y, z;
};

/* Callbacks, defined by the driver (reference compiler). */
unsigned cb_add(unsigned a, unsigned b);
unsigned cb_peek(const unsigned *p, unsigned n);
unsigned cb_args8(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                  unsigned f, unsigned g, unsigned h);
long long cb_i64(int a, long long b, int c, long long d);
struct triple cb_triple(unsigned seed);
unsigned char cb_u8(unsigned x);
signed char cb_s8(unsigned x);
short cb_s16(unsigned x);
extern unsigned drv_global;
extern int drv_table[8];

/* Functions under test. */
unsigned m_sum(const int *p, unsigned n);
void m_fill(unsigned *p, unsigned n, unsigned v);
unsigned m_bytes(unsigned char *p, unsigned n);
unsigned m_shorts(short *p, unsigned n);
unsigned m_schars(const signed char *p, unsigned n);
unsigned m_rec(struct rec *r, int k);
unsigned m_reccopy(struct rec *d, const struct rec *s);
unsigned m_local(unsigned n);
unsigned m_bigframe(unsigned n);
unsigned m_fib(unsigned n);
unsigned m_ack(unsigned m, unsigned n);
unsigned m_callout(unsigned a, unsigned b);
unsigned m_keep(unsigned a, unsigned b, unsigned c);
unsigned m_args8(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                 unsigned f, unsigned g, unsigned h);
unsigned m_args10(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                  unsigned f, unsigned g, unsigned h, unsigned i, unsigned j);
unsigned m_call8(unsigned x);
long long m_i64(long long a, long long b);
long long m_i64mixed(int a, long long b, int c, long long d);
unsigned long long m_u64ops(unsigned long long a, unsigned long long b,
                            unsigned s);
unsigned m_calli64(unsigned x);
unsigned m_fnptr(unsigned (*f)(unsigned, unsigned), unsigned x);
unsigned m_globals(unsigned x);
unsigned m_div(unsigned a, unsigned b);
int m_sdiv(int a, int b);
unsigned char m_retu8(unsigned x);
signed char m_rets8(unsigned x);
short m_rets16(unsigned x);
unsigned m_narrowargs(signed char a, unsigned char b, short c,
                      unsigned short d);
unsigned m_narrowcb(unsigned x);
struct triple m_triple(unsigned seed);
unsigned m_calltriple(unsigned seed);
unsigned m_string(const char *s);
unsigned m_selfptr(unsigned x);
extern unsigned tst_global;
extern short tst_shorts[6];

#endif /* METAG_EXEC_RUNG2_H */
