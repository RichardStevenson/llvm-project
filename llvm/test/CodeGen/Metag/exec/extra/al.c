//===-- al.c - extra execution test: alloca and variable-length arrays (the frame pointer) ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int ext(int);
int ext8(int, int, int, int, int, int, int, int);
int cb(int *p, int n);
int note(int *p);

/* The smallest case. */
int al_vla(int n) { int a[n]; int i, s = 0; for (i = 0; i < n; i++) a[i] = i * i; for (i = 0; i < n; i++) s += a[i]; return s; }

/* Two blocks alive together do not overlap. */
int al_two(int n) { char *p = __builtin_alloca(n), *q = __builtin_alloca(n + 3); int i, s = 0;
  for (i = 0; i < n; i++) p[i] = i;
  for (i = 0; i < n + 3; i++) q[i] = 100 + i;
  for (i = 0; i < n; i++) s += p[i] * 3;
  for (i = 0; i < n + 3; i++) s += q[i];
  return s + 1000 * (q - p >= n || p - q >= n + 3); }

/* Calls with stack arguments after the allocation: the array and the locals survive them. */
int al_call(int n) { int a[n]; int i, k = n * 7;
  for (i = 0; i < n; i++) a[i] = i + k;
  k += ext8(a[0], a[n - 1], 3, 4, 5, 6, 7, 8);
  k += ext8(1, 2, 3, 4, 5, 6, a[n / 2], k);
  for (i = 0; i < n; i++) k += a[i];
  return k; }

/* Incoming stack arguments read after the allocation. */
int al_args(int a, int b, int c, int d, int e, int f, int g, int h) { int v[a]; int i, s = 0;
  for (i = 0; i < a; i++) v[i] = g * i + h;
  for (i = 0; i < a; i++) s += v[i];
  return s + ext(g) - ext(h) + b + f; }

/* An array per iteration: the space is given back each time round (note
   counts how often it sees the address it saw first). */
int al_loop(int n) { int i, s = 0;
  for (i = 1; i <= n; i++) { int a[i * 16];
    a[0] = i; a[i * 16 - 1] = ext(i); s += note(a) + a[0] + a[i * 16 - 1]; }
  return s; }

/* Recursion: every level has its own array and its own frame pointer. */
int al_rec(int n) { int a[n + 1]; int i;
  if (n == 0) return 1;
  for (i = 0; i <= n; i++) a[i] = i;
  i = al_rec(n - 1);
  return i + a[n] + a[0] + a[n / 2]; }

/* The callee has a variable-length array of its own. */
int al_cb(int n) { int a[n]; int i, s;
  for (i = 0; i < n; i++) a[i] = i * 3;
  s = cb(a, n);
  for (i = 0; i < n; i++) s += a[i];
  return s; }

/* A variadic function with an array. */
int al_va(int n, ...) { __builtin_va_list ap; int a[n]; int i, s = 0;
  __builtin_va_start(ap, n);
  for (i = 0; i < n; i++) a[i] = __builtin_va_arg(ap, int);
  __builtin_va_end(ap);
  for (i = 0; i < n; i++) s = s * 31 + a[i];
  return s; }

/* A struct returned through the hidden pointer. */
struct al_s { int v[5]; };
struct al_s al_sret(int n) { struct al_s r; int a[n]; int i;
  for (i = 0; i < n; i++) a[i] = ext(i);
  for (i = 0; i < 5; i++) r.v[i] = a[i % n] + i;
  return r; }

/* 64-bit elements. */
long long al_ll(int n, long long x) { long long a[n]; int i;
  for (i = 0; i < n; i++) a[i] = x * (i + 1);
  x = 0;
  for (i = 0; i < n; i++) x += a[i] >> 3;
  return x; }

/* A fixed part of the frame too large for one instruction's offset. */
int al_far(int n) { int big[3000]; int a[n]; int i, s = 0;
  for (i = 0; i < 3000; i++) big[i] = ext(i);
  for (i = 0; i < n; i++) a[i] = big[i * 70] + ext8(i, 2, 3, 4, 5, 6, 7, big[2999 - i]);
  for (i = 0; i < n; i++) s += a[i] ^ big[2999 - i * 3];
  return s; }
