//===-- rung2_main.c - rung 2: driver ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Always built with the reference compiler.
//
//===----------------------------------------------------------------------===//

#include "harness.h"
#include "rung2.h"

unsigned drv_global = 0xa5a5;
int drv_table[8] = {5, -4, 3, -2, 1, 0, 9, -9};

unsigned cb_add(unsigned a, unsigned b) { return a + b * 2 + 1; }

unsigned cb_peek(const unsigned *p, unsigned n) {
  unsigned s = 0;
  while (n--)
    s = s * 17 + *p++;
  return s;
}

unsigned cb_args8(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                  unsigned f, unsigned g, unsigned h) {
  return a * 8 + b * 7 + c * 6 + d * 5 + e * 4 + f * 3 + g * 2 + h;
}

long long cb_i64(int a, long long b, int c, long long d) {
  return b + d * 2 + a - c;
}

struct triple cb_triple(unsigned seed) {
  struct triple t;
  t.x = seed + 1;
  t.y = seed + 2;
  t.z = seed * 3;
  return t;
}

unsigned char cb_u8(unsigned x) { return (unsigned char)(x + 200); }
signed char cb_s8(unsigned x) { return (signed char)(x + 100); }
short cb_s16(unsigned x) { return (short)(x * 12345); }

static unsigned mix(unsigned h, unsigned v) {
  h ^= v;
  h = (h << 5) | (h >> 27);
  return h * 0x01000193u + 0x9e3779b9u;
}

static unsigned fold64(unsigned long long v) {
  return (unsigned)v ^ ((unsigned)(v >> 32) * 31);
}

static int ibuf[40];
static unsigned ubuf[40];
static unsigned char bbuf[64];
static short sbuf[32];
static signed char cbuf[16] = {1, -2, 3, -4, 127, -128, 0, 55,
                               -55, 9, -9, 100, -100, 7, -7, 1};

int main(void) {
  unsigned i, h;
  struct rec r, r2;
  struct triple t;

  for (i = 0; i < 40; i++)
    ibuf[i] = (int)(i * 2654435761u) >> 8;
  report(0x2000, m_sum(ibuf, 40));

  m_fill(ubuf, 40, 0xc0ffee);
  report(0x2001, cb_peek(ubuf, 40));

  for (i = 0; i < 64; i++)
    bbuf[i] = (unsigned char)(i * 37);
  h = m_bytes(bbuf, 64);
  for (i = 0; i < 64; i++)
    h = mix(h, bbuf[i]);
  report(0x2002, h);

  for (i = 0; i < 32; i++)
    sbuf[i] = (short)(i * 4099 - 30000);
  h = m_shorts(sbuf, 32);
  for (i = 0; i < 32; i++)
    h = mix(h, (unsigned)sbuf[i]);
  report(0x2003, h);

  report(0x2004, m_schars(cbuf, 16));

  r.a = 1000;
  r.b = -5;
  r.c = 250;
  r.d = -120;
  for (i = 0; i < 4; i++)
    r.e[i] = (int)i * 111;
  h = 0;
  for (i = 0; i < 9; i++)
    h = mix(h, m_rec(&r, (int)i - 4));
  report(0x2005, h);
  report(0x2006, mix(m_reccopy(&r2, &r), (unsigned)(r2.e[1] + r2.b + r2.d)));

  report(0x2007, m_local(3) ^ m_local(0x10001));
  report(0x2008, m_bigframe(0x1234));
  report(0x2009, m_fib(15));
  report(0x200a, m_ack(2, 3));
  report(0x200b, m_callout(10, 20) ^ m_callout(0xffffffffu, 1));
  report(0x200c, m_keep(1, 2, 3) ^ m_keep(0x10000, 0x20000, 0x30000));
  report(0x200d, m_args8(1, 2, 3, 4, 5, 6, 7, 8));
  report(0x200e, m_args10(10, 9, 8, 7, 6, 5, 4, 3, 2, 1));
  report(0x200f, m_call8(100));
  report(0x2010, fold64((unsigned long long)m_i64(0x100000002LL, -7)));
  report(0x2011, fold64((unsigned long long)m_i64mixed(
                     5, 0x1122334455667788LL, 9, -0x0102030405060708LL)));
  h = 0;
  for (i = 0; i < 70; i += 7)
    h = mix(h, fold64(m_u64ops(0xfedcba9876543210ull >> (i & 31),
                               0x0123456789abcdefull + i, i)));
  report(0x2012, h);
  report(0x2013, m_calli64(77));
  report(0x2014, m_fnptr(cb_add, 9));
  h = 0;
  for (i = 0; i < 12; i++)
    h = mix(h, m_globals(i * 3 + 1));
  report(0x2015, mix(h, drv_global ^ tst_global));
  h = 0;
  for (i = 1; i < 20; i++)
    h = mix(h, m_div(i * 0x01234567u, i * i));
  report(0x2016, h);
  h = 0;
  for (i = 0; i < 20; i++)
    h = mix(h, (unsigned)m_sdiv((int)(i * 0x12345679u), (int)i - 10));
  report(0x2017, h);
  h = 0;
  for (i = 0; i < 300; i += 13)
    h = mix(mix(mix(h, m_retu8(i)), (unsigned)m_rets8(i)), (unsigned)m_rets16(i));
  report(0x2018, h);
  report(0x2019, m_narrowargs((signed char)-7, (unsigned char)250, (short)-300,
                              (unsigned short)65000));
  report(0x201a, m_narrowcb(60) ^ m_narrowcb(200));
  t = m_triple(12345);
  report(0x201b, t.x ^ t.y ^ t.z);
  report(0x201c, m_calltriple(99));
  report(0x201d, m_string("upward growing stack"));
  report(0x201e, m_selfptr(41));
  report(0x201f, (unsigned)tst_shorts[2] + (unsigned)tst_shorts[3] * 3);
  return 0;
}
