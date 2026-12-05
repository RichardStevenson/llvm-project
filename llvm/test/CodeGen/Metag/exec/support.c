//===-- support.c - runtime routines for the Metag execution tests ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Always built with the reference compiler.  32-bit division and soft
// float come from the reference toolchain's own library sources; this file
// adds what those leave out.
//
//===----------------------------------------------------------------------===//

typedef unsigned long long u64;
typedef unsigned int u32;

/* 32x32 -> 64 from 16-bit pieces: the core has no high-half multiply. */
static u64 mul32x32(u32 a, u32 b) {
  u32 al = a & 0xffff, ah = a >> 16, bl = b & 0xffff, bh = b >> 16;
  u32 ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
  u32 mid = (ll >> 16) + (lh & 0xffff) + (hl & 0xffff);
  u32 lo = (ll & 0xffff) | (mid << 16);
  u32 hi = hh + (lh >> 16) + (hl >> 16) + (mid >> 16);
  return ((u64)hi << 32) | lo;
}

u64 __muldi3(u64 a, u64 b) {
  u32 al = (u32)a, ah = (u32)(a >> 32), bl = (u32)b, bh = (u32)(b >> 32);
  u64 r = mul32x32(al, bl);
  u32 hi = (u32)(r >> 32) + al * bh + ah * bl;
  return ((u64)hi << 32) | (u32)r;
}

u64 __ashldi3(u64 a, int n) {
  u32 lo = (u32)a, hi = (u32)(a >> 32);
  n &= 63;
  if (n >= 32) {
    hi = lo << (n - 32);
    lo = 0;
  } else if (n) {
    hi = (hi << n) | (lo >> (32 - n));
    lo <<= n;
  }
  return ((u64)hi << 32) | lo;
}

u64 __lshrdi3(u64 a, int n) {
  u32 lo = (u32)a, hi = (u32)(a >> 32);
  n &= 63;
  if (n >= 32) {
    lo = hi >> (n - 32);
    hi = 0;
  } else if (n) {
    lo = (lo >> n) | (hi << (32 - n));
    hi >>= n;
  }
  return ((u64)hi << 32) | lo;
}

long long __ashrdi3(long long a, int n) {
  u32 lo = (u32)a;
  int hi = (int)(a >> 32);
  n &= 63;
  if (n >= 32) {
    lo = (u32)(hi >> (n - 32));
    hi >>= 31;
  } else if (n) {
    lo = (lo >> n) | ((u32)hi << (32 - n));
    hi >>= n;
  }
  return (long long)(((u64)(u32)hi << 32) | lo);
}

u32 __umodsi3(u32 n, u32 d) { return n - (n / d) * d; }

int __modsi3(int n, int d) { return n - (n / d) * d; }

void *memcpy(void *d, const void *s, unsigned n) {
  unsigned char *a = d;
  const unsigned char *b = s;
  while (n--)
    *a++ = *b++;
  return d;
}

void *memmove(void *d, const void *s, unsigned n) {
  unsigned char *a = d;
  const unsigned char *b = s;
  if (a < b) {
    while (n--)
      *a++ = *b++;
  } else {
    while (n--)
      a[n] = b[n];
  }
  return d;
}

void *memset(void *d, int c, unsigned n) {
  unsigned char *a = d;
  while (n--)
    *a++ = (unsigned char)c;
  return d;
}

/* Not-a-number tests.  The reference library has these two as routines
   that return without a result (its own compiler never calls them), so
   --lib1-skip must leave its versions out.  No floating-point operation is
   used here: the values are looked at as bits. */
int __unordsf2(float a, float b) {
  union { float f; u32 u; } x, y;
  x.f = a;
  y.f = b;
  return (x.u & 0x7fffffffu) > 0x7f800000u || (y.u & 0x7fffffffu) > 0x7f800000u;
}

int __unorddf2(double a, double b) {
  union { double d; u64 u; } x, y;
  x.d = a;
  y.d = b;
  return (x.u & 0x7fffffffffffffffull) > 0x7ff0000000000000ull ||
         (y.u & 0x7fffffffffffffffull) > 0x7ff0000000000000ull;
}
