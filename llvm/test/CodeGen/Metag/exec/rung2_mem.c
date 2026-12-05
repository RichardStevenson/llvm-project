//===-- rung2_mem.c - rung 2: loads, stores, frames and calls ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Built once with the reference compiler and once with the compiler under
// test.  The driver (rung2_main.c, reference compiler) calls into this
// file and this file calls back into the driver, so both directions of the
// calling convention are exercised.
//
//===----------------------------------------------------------------------===//

#include "rung2.h"

unsigned tst_global = 0x1234;
short tst_shorts[6] = {-3, 7, -32768, 32767, 100, -100};
static unsigned tst_private[4] = {1, 2, 3, 4};

unsigned m_sum(const int *p, unsigned n) {
  int s = 0;
  unsigned i;
  for (i = 0; i < n; i++)
    s += p[i];
  return (unsigned)s;
}

void m_fill(unsigned *p, unsigned n, unsigned v) {
  unsigned i;
  for (i = 0; i < n; i++)
    p[i] = v + i * 3;
}

unsigned m_bytes(unsigned char *p, unsigned n) {
  unsigned i, s = 0;
  for (i = 0; i < n; i++) {
    p[i] = (unsigned char)(p[i] * 5 + i);
    s += p[i];
  }
  return s;
}

unsigned m_shorts(short *p, unsigned n) {
  unsigned i;
  int s = 0;
  for (i = 0; i < n; i++) {
    s += p[i];
    p[i] = (short)(p[i] - (int)i * 1000);
  }
  return (unsigned)s;
}

unsigned m_schars(const signed char *p, unsigned n) {
  int s = 0;
  while (n--)
    s = s * 3 + *p++;
  return (unsigned)s;
}

unsigned m_rec(struct rec *r, int k) {
  r->a += k;
  r->b = (short)(r->b - k);
  r->c = (unsigned char)(r->c + 200);
  r->d = (signed char)(r->d - 100);
  r->e[k & 3] ^= r->a;
  return (unsigned)(r->a + r->b + r->c + r->d + r->e[0] + r->e[3]);
}

unsigned m_reccopy(struct rec *d, const struct rec *s) {
  *d = *s;
  d->e[1] = 77;
  return (unsigned)(d->a ^ d->e[2]);
}

unsigned m_local(unsigned n) {
  unsigned buf[16], i, s = 0;
  for (i = 0; i < 16; i++)
    buf[i] = n * (i + 1);
  for (i = 0; i < 16; i += 3)
    s ^= buf[i] + cb_peek(buf, 16);
  return s;
}

/* A frame too large for the short stack-pointer offsets. */
unsigned m_bigframe(unsigned n) {
  unsigned big[2500], i;
  volatile unsigned char tail[3];
  for (i = 0; i < 2500; i++)
    big[i] = i ^ n;
  tail[0] = (unsigned char)n;
  tail[2] = (unsigned char)(n >> 8);
  return big[0] + big[1234] + big[2499] + cb_peek(big + 2400, 100) + tail[0] +
         tail[2];
}

unsigned m_fib(unsigned n) { return n < 2 ? n : m_fib(n - 1) + m_fib(n - 2); }

unsigned m_ack(unsigned m, unsigned n) {
  if (m == 0)
    return n + 1;
  if (n == 0)
    return m_ack(m - 1, 1);
  return m_ack(m - 1, m_ack(m, n - 1));
}

unsigned m_callout(unsigned a, unsigned b) {
  return cb_add(a, b) + cb_add(b, 5) * 3;
}

/* Values that must survive calls. */
unsigned m_keep(unsigned a, unsigned b, unsigned c) {
  unsigned x = cb_add(a, 1);
  unsigned y = cb_add(b, x);
  unsigned z = cb_add(c, y);
  return a + 2 * b + 3 * c + 5 * x + 7 * y + 11 * z;
}

unsigned m_args8(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                 unsigned f, unsigned g, unsigned h) {
  return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h;
}

unsigned m_args10(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
                  unsigned f, unsigned g, unsigned h, unsigned i, unsigned j) {
  return (a ^ b) + (c ^ d) * 3 + (e ^ f) * 5 + (g ^ h) * 7 + (i - j) * 11;
}

unsigned m_call8(unsigned x) {
  unsigned r = cb_args8(x, x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, x + 7);
  return r ^ cb_args8(8, 7, 6, 5, 4, 3, 2, x);
}

long long m_i64(long long a, long long b) { return a * 3 + b; }

long long m_i64mixed(int a, long long b, int c, long long d) {
  return b - d + a + ((long long)c << 33);
}

unsigned long long m_u64ops(unsigned long long a, unsigned long long b,
                            unsigned s) {
  unsigned long long r = (a + b) ^ (a - b);
  r += (a << (s & 63)) | (b >> (s & 63));
  if (a < b)
    r = ~r;
  return r * 0x100000001ull;
}

unsigned m_calli64(unsigned x) {
  long long r = cb_i64((int)x, 0x123456789abcdefLL + x, -(int)x,
                       -0x0fedcba987654321LL);
  return (unsigned)r ^ (unsigned)(r >> 32);
}

unsigned m_fnptr(unsigned (*f)(unsigned, unsigned), unsigned x) {
  return f(x, 3) + f(4, x);
}

unsigned m_globals(unsigned x) {
  tst_global += x;
  drv_global ^= tst_global;
  drv_table[x & 7] += (int)x;
  tst_private[x & 3] += drv_table[(x + 1) & 7];
  return tst_private[0] + tst_private[1] + tst_private[2] + tst_private[3] +
         (unsigned)tst_shorts[x % 6];
}

unsigned m_div(unsigned a, unsigned b) { return a / (b | 1) + a % (b | 1); }

int m_sdiv(int a, int b) {
  if (b == 0)
    b = 3;
  if (a == (int)0x80000000 && b == -1)
    b = 7;
  return a / b - a % b;
}

unsigned char m_retu8(unsigned x) { return (unsigned char)(x * 3); }
signed char m_rets8(unsigned x) { return (signed char)(x * 3); }
short m_rets16(unsigned x) { return (short)(x * 5); }

unsigned m_narrowargs(signed char a, unsigned char b, short c,
                      unsigned short d) {
  return (unsigned)(a * 1000 + b * 100 + c * 10 + d);
}

unsigned m_narrowcb(unsigned x) {
  return (unsigned)(cb_u8(x) + cb_s8(x) * 256 + cb_s16(x) * 65536);
}

struct triple m_triple(unsigned seed) {
  struct triple t;
  t.x = seed;
  t.y = seed * seed;
  t.z = ~seed;
  return t;
}

unsigned m_calltriple(unsigned seed) {
  struct triple t = cb_triple(seed);
  return t.x + t.y * 2 + t.z * 3;
}

unsigned m_string(const char *s) {
  static const char key[] = "metag";
  unsigned h = 0, i = 0;
  while (*s)
    h = h * 33 + (unsigned char)*s++ + (unsigned char)key[i++ % 5];
  return h;
}

static unsigned helper(unsigned *p) { return (*p)++ * 2; }

unsigned m_selfptr(unsigned x) {
  unsigned v = x;
  unsigned a = helper(&v);
  unsigned b = cb_peek(&v, 1);
  return a + b + v;
}
