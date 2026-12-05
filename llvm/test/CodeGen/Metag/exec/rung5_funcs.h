//===-- rung5_funcs.h - variadic functions and va_list, one copy for each compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Included twice, like rung4_funcs.h: by rung5_varargs.c (compiler under
// test, prefix t_) and by rung5_main.c (reference compiler, prefix d_).
// Each copy defines variadic functions and calls the other copy's, and a
// va_list started by one copy is read by the other.
//
// A format string says what follows: i int, l long long, d double,
// p pointer to int, s struct of three words, b struct of five words,
// c struct of five bytes, w struct of one word, q struct holding a long long.

#include <stdarg.h>

#ifndef RUNG5_TYPES
#define RUNG5_TYPES
struct V1 { int a[1]; };
struct V3 { int a[3]; };
struct V5 { int a[5]; };
struct VC5 { char c[5]; };
struct VLL { long long l; };

static unsigned mixw(unsigned h, unsigned v) { return h * 31 + v; }
static unsigned mixl(unsigned h, long long v) {
  return mixw(mixw(h, (unsigned)v), (unsigned)((unsigned long long)v >> 32));
}
static unsigned mixd(unsigned h, double d) {
  union { double d; unsigned w[2]; } u;
  u.d = d;
  return mixw(mixw(h, u.w[0]), u.w[1]);
}
static double bits2d(unsigned lo, unsigned hi) {
  union { double d; unsigned w[2]; } u;
  u.w[0] = lo; u.w[1] = hi;
  return u.d;
}

#define RUNG5_PROTOS(P)                                                        \
  unsigned P(v_fmt)(const char *, ...);                                        \
  unsigned P(v_list)(const char *, va_list);                                   \
  unsigned P(v_fwd)(const char *, ...);                                        \
  unsigned P(v_copy)(const char *, ...);                                       \
  unsigned P(v_named2)(int, long long, const char *, ...);                     \
  unsigned P(v_named5)(int, int, int, int, const char *, ...);                 \
  unsigned P(v_named7)(int, int, int, int, int, int, const char *, ...);       \
  unsigned P(v_struct)(struct V3, const char *, ...);                          \
  long long P(v_retll)(int, ...);                                              \
  int P(v_last)(int, ...);

#define RUNG5_T(n) t_##n
#define RUNG5_D(n) d_##n
RUNG5_PROTOS(RUNG5_T)
RUNG5_PROTOS(RUNG5_D)
#endif // RUNG5_TYPES

// Read arguments as the format says and hash them in order.
unsigned PFX(v_list)(const char *fmt, va_list ap) {
  unsigned h = 17;
  int i;
  for (; *fmt; fmt++) {
    switch (*fmt) {
    case 'i': h = mixw(h, (unsigned)va_arg(ap, int)); break;
    case 'l': h = mixl(h, va_arg(ap, long long)); break;
    case 'd': h = mixd(h, va_arg(ap, double)); break;
    case 'p': h = mixw(h, (unsigned)*va_arg(ap, int *)); break;
    case 's': {
      struct V3 s = va_arg(ap, struct V3);
      for (i = 0; i < 3; i++) h = mixw(h, (unsigned)s.a[i]);
      break;
    }
    case 'b': {
      struct V5 s = va_arg(ap, struct V5);
      for (i = 0; i < 5; i++) h = mixw(h, (unsigned)s.a[i]);
      break;
    }
    case 'c': {
      struct VC5 s = va_arg(ap, struct VC5);
      for (i = 0; i < 5; i++) h = mixw(h, (unsigned char)s.c[i]);
      break;
    }
    case 'w': h = mixw(h, (unsigned)va_arg(ap, struct V1).a[0] + 1); break;
    case 'q': h = mixl(h, va_arg(ap, struct VLL).l + 3); break;
    default: h = mixw(h, 0xbad); break;
    }
  }
  return h;
}

unsigned PFX(v_fmt)(const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = PFX(v_list)(fmt, ap);
  va_end(ap);
  return h;
}

// Start the list here, read it in the other compiler's code.
unsigned PFX(v_fwd)(const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = OTHER(v_list)(fmt, ap);
  va_end(ap);
  return h + 1;
}

// Read one int here, then hand copies of the rest to both readers.
unsigned PFX(v_copy)(const char *fmt, ...) {
  va_list ap, aq;
  unsigned h;
  va_start(ap, fmt);
  h = (unsigned)va_arg(ap, int);
  va_copy(aq, ap);
  h = mixw(h, OTHER(v_list)(fmt, aq));
  va_end(aq);
  h = mixw(h, PFX(v_list)(fmt, ap));
  va_end(ap);
  return h;
}

unsigned PFX(v_named2)(int a, long long b, const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = PFX(v_list)(fmt, ap);
  va_end(ap);
  return mixl(mixw(h, (unsigned)a), b);
}

unsigned PFX(v_named5)(int a, int b, int c, int d, const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = PFX(v_list)(fmt, ap);
  va_end(ap);
  return mixw(h, (unsigned)(a + 3 * b + 5 * c + 7 * d));
}

unsigned PFX(v_named7)(int a, int b, int c, int d, int e, int f,
                       const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = PFX(v_list)(fmt, ap);
  va_end(ap);
  return mixw(h, (unsigned)(a + 3 * b + 5 * c + 7 * d + 11 * e + 13 * f));
}

unsigned PFX(v_struct)(struct V3 s, const char *fmt, ...) {
  va_list ap;
  unsigned h;
  va_start(ap, fmt);
  h = PFX(v_list)(fmt, ap);
  va_end(ap);
  return mixw(mixw(mixw(h, (unsigned)s.a[0]), (unsigned)s.a[1]), (unsigned)s.a[2]);
}

long long PFX(v_retll)(int n, ...) {
  va_list ap;
  long long s = 0;
  va_start(ap, n);
  while (n--)
    s = s * 3 + va_arg(ap, long long);
  va_end(ap);
  return s;
}

// Skip n ints and return the one after them.
int PFX(v_last)(int n, ...) {
  va_list ap;
  int r;
  va_start(ap, n);
  while (n--)
    (void)va_arg(ap, int);
  r = va_arg(ap, int);
  va_end(ap);
  return r;
}

// ---- callers of the other compiler's copy --------------------------------------

unsigned PFX(c_var)(unsigned seed, int which) {
  int k = (int)(seed >> 3), x = (int)(seed * 7), y = (int)(seed ^ 0x5a5a);
  long long l = ((long long)(int)seed << 29) + k, m = -l + 12345;
  double d = bits2d(seed * 3, seed ^ 0x40000000u), e = bits2d(k, seed + 9);
  struct V1 v1; struct V3 v3; struct V5 v5; struct VC5 c5; struct VLL q;
  int i;
  v1.a[0] = k ^ 0x1111;
  for (i = 0; i < 3; i++) v3.a[i] = k * (i + 2);
  for (i = 0; i < 5; i++) { v5.a[i] = x - i * 1000; c5.c[i] = (char)(seed >> i); }
  q.l = l ^ 0x123456789ll;
  switch (which) {
  case 0: return OTHER(v_fmt)("");
  case 1: return OTHER(v_fmt)("i", k);
  case 2: return OTHER(v_fmt)("iii", k, x, y);
  case 3: return OTHER(v_fmt)("il", k, l);
  case 4: return OTHER(v_fmt)("li", l, k);
  case 5: return OTHER(v_fmt)("d", d);
  case 6: return OTHER(v_fmt)("idi", k, d, x);
  case 7: return OTHER(v_fmt)("iiiiil", 1, k, 3, x, 5, l);
  case 8: return OTHER(v_fmt)("iiiil", 1, k, 3, x, l);
  case 9: return OTHER(v_fmt)("ldld", l, d, m, e);
  case 10: return OTHER(v_fmt)("s", v3);
  case 11: return OTHER(v_fmt)("is", k, v3);
  case 12: return OTHER(v_fmt)("iiis", k, x, y, v3);
  case 13: return OTHER(v_fmt)("iiiis", k, x, y, 4, v3);
  case 14: return OTHER(v_fmt)("cwq", c5, v1, q);
  case 15: return OTHER(v_fmt)("ibi", k, v5, x);
  case 16: return OTHER(v_fmt)("pip", &x, k, &y);
  case 17: return OTHER(v_fmt)("iiiiiiiiiiii", 1, k, 3, x, 5, y, 7, k, 9, x, 11, y);
  case 18: return OTHER(v_fmt)("wiwlwsw", v1, k, v1, l, v1, v3, v1);
  case 19: return OTHER(v_fwd)("ildsic", k, l, d, v3, x, c5);
  case 20: return OTHER(v_copy)("lsid", k, l, v3, x, d);
  case 21: return OTHER(v_named2)(k, l, "il", x, m);
  case 22: return OTHER(v_named2)(k, l, "ld", m, d);
  case 23: return OTHER(v_named5)(1, k, 3, x, "l", l);
  case 24: return OTHER(v_named5)(1, k, 3, x, "ild", y, l, d);
  case 25: return OTHER(v_named5)(1, k, 3, x, "s", v3);
  case 26: return OTHER(v_named7)(1, k, 3, x, 5, y, "ilds", k, l, d, v3);
  case 27: return OTHER(v_named7)(1, k, 3, x, 5, y, "l", l);
  case 28: return OTHER(v_struct)(v3, "il", k, l);
  case 29: return OTHER(v_struct)(v3, "sd", v3, d);
  case 30: {
    long long r = OTHER(v_retll)(3, l, m, (long long)k);
    return mixl(1, r);
  }
  case 31: return (unsigned)OTHER(v_last)(0, k);
  case 32: return (unsigned)OTHER(v_last)(4, 1, 2, 3, 4, k);
  case 33: return (unsigned)OTHER(v_last)(5, 1, 2, 3, 4, 5, x);
  case 34: return (unsigned)OTHER(v_last)(9, 1, 2, 3, 4, 5, 6, 7, 8, 9, y);
  default: return 0;
  }
}
