//===-- sj.c - extra execution test: __builtin_setjmp and __builtin_longjmp ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
int ext(int);

static void *buf[5];
static void *buf2[5];

__attribute__((noinline)) static void jump(int n) {
  if (n > 0)
    __builtin_longjmp(buf, 1);
}

/* Longjmp from a few calls down. */
__attribute__((noinline)) static int deep(int n) {
  if (n == 0)
    __builtin_longjmp(buf, 1);
  return deep(n - 1) + ext(n);
}

/* Values kept in callee-saved registers before the setjmp, used after the
   longjmp; no frame pointer otherwise. */
int sj_keep(int a, int b) {
  int x = ext(a), y = ext(b), z = a * b;
  if (__builtin_setjmp(buf))
    return x * 3 + y * 5 + z + 1000;
  jump(a);
  return x + y + z;
}

/* Longjmp from several frames down; the caller's registers must survive
   the return. */
int sj_deep(int n) {
  int r = ext(n);
  volatile int path = 0;
  if (__builtin_setjmp(buf) == 0) {
    path = 1;
    r += deep(n);
    return -1;
  }
  return r * 7 + path;
}

/* A variable-length array before the setjmp and an alloca after it: the
   stack pointer is restored to its value at the setjmp. */
int sj_vla(int n) {
  char a[n];
  int i, s = 0;
  for (i = 0; i < n; i++)
    a[i] = (char)ext(i);
  if (__builtin_setjmp(buf2)) {
    for (i = 0; i < n; i++)
      s += a[i];
    return s;
  }
  {
    int *q = __builtin_alloca(n * sizeof(int));
    for (i = 0; i < n; i++)
      q[i] = ext(i);
    if (q[n - 1] != ext(n - 1))
      return -2;
    __builtin_longjmp(buf2, 1);
  }
}

/* Setjmp twice in one function, in a loop; the counter lives in memory
   (volatile) as the C rules ask. */
int sj_loop(int n) {
  volatile int count = 0;
  if (__builtin_setjmp(buf) == 0)
    count += 1;
  else
    count += 100;
  if (count < 100 * n)
    jump(1);
  if (__builtin_setjmp(buf2) == 0)
    count += 10000;
  return count;
}

/* The return value of the setjmp used as a value. */
int sj_value(int n) {
  int v = __builtin_setjmp(buf);
  if (v == 0)
    jump(n);
  return v * 10 + ext(n);
}
