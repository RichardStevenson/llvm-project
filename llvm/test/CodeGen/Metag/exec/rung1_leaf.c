//===-- rung1_leaf.c - rung 1: leaf integer functions ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Arithmetic, logic, shifts, compares and loops with no memory access and
// no calls.  Built once with the reference compiler and once with the
// compiler under test; rung1_main.c calls every function with the same
// inputs and the two result streams must match.
//
//===----------------------------------------------------------------------===//

unsigned l_add(unsigned a, unsigned b) { return a + b; }
unsigned l_sub(unsigned a, unsigned b) { return a - b; }
unsigned l_and(unsigned a, unsigned b) { return a & b; }
unsigned l_or(unsigned a, unsigned b) { return a | b; }
unsigned l_xor(unsigned a, unsigned b) { return a ^ b; }
unsigned l_not(unsigned a, unsigned b) { return ~a ^ b; }
unsigned l_neg(unsigned a, unsigned b) { return -a + b; }
unsigned l_mul(unsigned a, unsigned b) { return a * b; }
unsigned l_mulc(unsigned a, unsigned b) { return a * 1000003u + b * 7u; }
unsigned l_shl(unsigned a, unsigned b) { return a << (b & 31); }
unsigned l_shr(unsigned a, unsigned b) { return a >> (b & 31); }
unsigned l_sar(unsigned a, unsigned b) { return (unsigned)((int)a >> (b & 31)); }
unsigned l_shc(unsigned a, unsigned b) {
  return (a << 5) ^ (b >> 9) ^ (unsigned)((int)a >> 17) ^ (b << 31);
}
unsigned l_rotl(unsigned a, unsigned b) {
  unsigned n = b & 31;
  return n ? (a << n) | (a >> (32 - n)) : a;
}

/* Constants of every size. */
unsigned l_big(unsigned a, unsigned b) { return a + 0x12345678u - b; }
unsigned l_imm16(unsigned a, unsigned b) { return (a + 40000u) ^ (b + 65535u); }
unsigned l_immneg(unsigned a, unsigned b) { return (a - 5u) + (b - 32768u); }
unsigned l_andffff(unsigned a, unsigned b) { return (a & 0xffffu) | (b & 0xff00u); }
unsigned l_orhi(unsigned a, unsigned b) { return (a | 0xabcd0000u) ^ (b & 0x7fff8000u); }
unsigned l_small(unsigned a, unsigned b) { return (a + 255u) - (b & 255u) + 1u; }

/* Compares, signed and unsigned. */
unsigned l_eq(unsigned a, unsigned b) { return a == b; }
unsigned l_ne(unsigned a, unsigned b) { return a != b; }
unsigned l_lts(unsigned a, unsigned b) { return (int)a < (int)b; }
unsigned l_les(unsigned a, unsigned b) { return (int)a <= (int)b; }
unsigned l_gts(unsigned a, unsigned b) { return (int)a > (int)b; }
unsigned l_ges(unsigned a, unsigned b) { return (int)a >= (int)b; }
unsigned l_ltu(unsigned a, unsigned b) { return a < b; }
unsigned l_leu(unsigned a, unsigned b) { return a <= b; }
unsigned l_gtu(unsigned a, unsigned b) { return a > b; }
unsigned l_geu(unsigned a, unsigned b) { return a >= b; }
unsigned l_cmpc(unsigned a, unsigned b) {
  return (a < 65535u) + 2 * ((int)b > -3) + 4 * (a >= 0x10000u) +
         8 * ((int)b <= 1000);
}
unsigned l_maxs(unsigned a, unsigned b) { return (int)a > (int)b ? a : b; }
unsigned l_minu(unsigned a, unsigned b) { return a < b ? a : b; }
unsigned l_abs(unsigned a, unsigned b) {
  int x = (int)a - (int)b;
  return x < 0 ? -x : x;
}
unsigned l_sel(unsigned a, unsigned b) { return a ? b : 7u; }
unsigned l_chain(unsigned a, unsigned b) {
  if (a < 10)
    return b + 1;
  if (a < 1000) {
    if (b & 1)
      return a ^ b;
    return a - b;
  }
  if ((int)a < 0)
    return ~b;
  return a + b + 3;
}
unsigned l_switch(unsigned a, unsigned b) {
  switch (a & 7) {
  case 0:
    return b + 11;
  case 1:
    return b ^ 0x55;
  case 2:
    return b << 3;
  case 3:
    return b >> 2;
  case 5:
    return b * 9;
  case 6:
    return ~b;
  default:
    return a;
  }
}

/* Widening and narrowing. */
unsigned l_sext8(unsigned a, unsigned b) { return (unsigned)(signed char)a + b; }
unsigned l_sext16(unsigned a, unsigned b) { return (unsigned)(short)a ^ b; }
unsigned l_zext8(unsigned a, unsigned b) { return (unsigned char)a + (unsigned char)b; }
unsigned l_zext16(unsigned a, unsigned b) { return (unsigned short)a * (unsigned short)b; }

/* Loops. */
unsigned l_sum(unsigned a, unsigned b) {
  unsigned n = a & 63, s = b, i;
  for (i = 0; i < n; i++)
    s += (i * i) ^ (s >> 3);
  return s;
}
unsigned l_gcd(unsigned a, unsigned b) {
  a = (a & 0xffff) | 1;
  b = (b & 0xffff) | 1;
  while (a != b) {
    if (a > b)
      a -= b;
    else
      b -= a;
  }
  return a;
}
unsigned l_popcount(unsigned a, unsigned b) {
  unsigned c = 0;
  a ^= b;
  while (a) {
    c += a & 1;
    a >>= 1;
  }
  return c;
}
unsigned l_clz(unsigned a, unsigned b) {
  unsigned n = 0;
  a |= b >> 28;
  if (!a)
    return 32;
  while (!(a & 0x80000000u)) {
    a <<= 1;
    n++;
  }
  return n;
}
unsigned l_fib(unsigned a, unsigned b) {
  unsigned x = 0, y = 1, n = a & 31, t;
  while (n--) {
    t = x + y;
    x = y;
    y = t;
  }
  return x + b;
}
unsigned l_isqrt(unsigned a, unsigned b) {
  unsigned r = 0, bit = 1u << 30;
  a ^= b;
  while (bit > a)
    bit >>= 2;
  while (bit) {
    if (a >= r + bit) {
      a -= r + bit;
      r = (r >> 1) + bit;
    } else
      r >>= 1;
    bit >>= 2;
  }
  return r;
}
unsigned l_collatz(unsigned a, unsigned b) {
  unsigned n = (a & 0xfff) + 1, steps = 0;
  while (n != 1 && steps < 200) {
    n = (n & 1) ? 3 * n + 1 : n >> 1;
    steps++;
  }
  return steps + b;
}
unsigned l_nested(unsigned a, unsigned b) {
  unsigned i, j, s = 0;
  for (i = 0; i < (a & 7); i++)
    for (j = i; j < (b & 15); j++)
      s = s * 31 + (i ^ j);
  return s;
}

/* All six register arguments. */
unsigned l_six(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e,
               unsigned f) {
  return a - 2 * b + 3 * c - 4 * d + 5 * e - 6 * f;
}
unsigned l_three(unsigned a, unsigned b, unsigned c) {
  return (a & b) | (~a & c);
}
