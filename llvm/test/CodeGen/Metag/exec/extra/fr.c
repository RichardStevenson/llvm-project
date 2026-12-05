//===-- fr.c - extra execution test: frames of 64K and more ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int ext(int);
int ext8(int, int, int, int, int, int, int, int);
int note(char *p);

/* 80000 bytes of locals, read at both ends and in between. */
int fr_big(int n) { int a[20000]; int i, s = 0;
  for (i = 0; i < 20000; i++) a[i] = ext(i);
  for (i = 0; i < 20000; i += n) s += a[i];
  return s + a[19999] * 3 + a[0]; }

/* Incoming stack arguments read across a large frame. */
int fr_args(int a, int b, int c, int d, int e, int f, int g, int h) { char buf[70000]; int i;
  for (i = 0; i < 70000; i++) buf[i] = (char)(i * g);
  return buf[69999] + buf[h] + a + b * 3 + c + d + e + f * 5 + g + h * 7 + ext(buf[35000]); }

/* Outgoing stack arguments with a large frame. */
int fr_call(int n) { short v[40000]; int i;
  for (i = 0; i < 40000; i++) v[i] = (short)(i ^ n);
  return ext8(v[1], v[39999], v[20000], 4, 5, 6, v[n], v[39998]); }

/* A large fixed frame and a variable-length array (the frame pointer). */
int fr_vla(int n) { int big[20000]; int a[n]; int i, s = 0;
  for (i = 0; i < 20000; i++) big[i] = ext(i);
  for (i = 0; i < n; i++) a[i] = big[i * 300] + ext8(i, 2, 3, 4, 5, 6, 7, big[19999 - i]);
  for (i = 0; i < n; i++) s += a[i] ^ big[19999 - i * 3];
  return s; }

/* Recursion: each level has its own 70000-byte frame. */
int fr_rec(int n) { char b[70000]; int up; b[0] = (char)n; b[69999] = (char)(n * 3); up = note(b);
  if (n == 0) return 1 + 1000 * up;
  return fr_rec(n - 1) + b[0] + b[69999] + 1000 * up; }

/* Callee-saved registers kept across calls in a large frame. */
int fr_keep(int a, int b) { int x[20000]; int i;
  for (i = 0; i < 20000; i++) x[i] = i;
  x[0] = ext(a); x[19999] = ext(b);
  return a * 7 + b + x[0] + x[19999] + x[12345]; }

/* 64-bit values at the far end of a large frame. */
long long fr_ll(int n, long long y) { long long a[9000]; int i;
  for (i = 0; i < 9000; i++) a[i] = y * i;
  return a[8999] + a[n] + a[0]; }
