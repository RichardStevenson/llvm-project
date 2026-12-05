//===-- rung4_funcs.h - struct passing and return, one copy for each compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Included twice: by rung4_struct.c (built by the compiler under test, names
// prefixed t_) and by rung4_main.c (built by the reference compiler, names
// prefixed d_).  Every c_ function builds arguments from a seed and calls
// the *other* copy's a_ (argument) or r_ (return) function, so each
// signature is crossed in both directions.
//
// Before including, define PFX(n) and OTHER(n).

#ifndef RUNG4_TYPES
#define RUNG4_TYPES
struct W1 { int a[1]; };  struct W2 { int a[2]; };  struct W3 { int a[3]; };
struct W4 { int a[4]; };  struct W5 { int a[5]; };  struct W6 { int a[6]; };
struct W7 { int a[7]; };  struct W8 { int a[8]; };  struct W12 { int a[12]; };
struct W40 { int a[40]; };
struct C1 { char c[1]; }; struct C3 { char c[3]; }; struct C5 { char c[5]; };
struct C9 { char c[9]; }; struct H3 { short s[3]; };
struct CI { char c; int i; };
struct LL { long long l; };
struct ILL { int i; long long l; };
struct DD { double d; };
struct FI { float f; int i; };
union U { int i; char c[4]; short s; };
struct N3 { struct W1 a; struct W2 b; };

typedef unsigned (*w3fn)(struct W3, int, struct W2);

static unsigned hw(const int *p, int n, unsigned h) {
  while (n--)
    h = h * 31 + (unsigned)*p++;
  return h;
}
static unsigned hc(const char *p, int n, unsigned h) {
  while (n--)
    h = h * 131 + (unsigned char)*p++;
  return h;
}
static unsigned hs(const short *p, int n, unsigned h) {
  while (n--)
    h = h * 37 + (unsigned)(int)*p++;
  return h;
}
static unsigned hl(long long v, unsigned h) {
  return (h * 41 + (unsigned)v) * 43 + (unsigned)((unsigned long long)v >> 32);
}
static unsigned hd(double d, unsigned h) {
  union { double d; unsigned w[2]; } u;
  u.d = d;
  return (h * 47 + u.w[0]) * 53 + u.w[1];
}
static unsigned hf(float f, unsigned h) {
  union { float f; unsigned w; } u;
  u.f = f;
  return h * 59 + u.w;
}
// Fill an object with bytes that depend on the seed and the position.
static void fill(void *p, int n, unsigned seed) {
  unsigned char *b = (unsigned char *)p;
  int i;
  for (i = 0; i < n; i++) {
    seed = seed * 1103515245u + 12345u;
    b[i] = (unsigned char)(seed >> 16);
  }
}
#define FILL(v, seed) fill(&(v), sizeof(v), (seed))
#define HW(s, h) hw((s).a, sizeof((s).a) / 4, (h))
#define HC(s, h) hc((s).c, sizeof((s).c), (h))

#define RUNG4_PROTOS(P)                                                        \
  unsigned P(a_w1)(struct W1, int);                                            \
  unsigned P(a_w2)(int, struct W2);                                            \
  unsigned P(a_w3)(struct W3, int);                                            \
  unsigned P(a_iw3i)(int, struct W3, int);                                     \
  unsigned P(a_w4)(struct W4, struct W4);                                      \
  unsigned P(a_w5)(struct W5, int, int);                                       \
  unsigned P(a_w6)(struct W6, int);                                            \
  unsigned P(a_w7)(struct W7, int);                                            \
  unsigned P(a_w8)(int, struct W8, int);                                       \
  unsigned P(a_w12)(struct W12, int);                                          \
  unsigned P(a_strad3)(int, int, int, int, int, struct W3);                    \
  unsigned P(a_strad2)(int, int, int, int, int, struct W2, int);               \
  unsigned P(a_w3w3)(struct W3, struct W3, int);                               \
  unsigned P(a_w2x4)(struct W2, struct W2, struct W2, struct W2);              \
  unsigned P(a_narrow)(struct C1, struct C3, struct C5, struct C9, struct H3,  \
                       struct CI);                                             \
  unsigned P(a_ll)(int, struct LL, struct ILL, long long);                     \
  unsigned P(a_dd)(struct DD, int, struct FI);                                 \
  unsigned P(a_un)(union U, struct N3, char, short);                           \
  unsigned P(a_mix)(char, struct W2, short, long long, struct W1, int);        \
  unsigned P(a_mod)(struct W3, struct C5);                                     \
  unsigned P(a_w40)(int, struct W40, int);                                     \
  struct W40 P(r_w40)(int, struct W40);                                        \
  struct W1 P(r_w1)(int);                                                      \
  struct W2 P(r_w2)(int, int);                                                 \
  struct C3 P(r_c3)(int);                                                      \
  struct C5 P(r_c5)(int);                                                      \
  struct H3 P(r_h3)(int);                                                      \
  struct CI P(r_ci)(int);                                                      \
  struct LL P(r_ll)(long long);                                                \
  struct DD P(r_dd)(int, int);                                                 \
  union U P(r_u)(int);                                                         \
  struct W3 P(r_w3)(int);                                                      \
  struct W4 P(r_w4)(struct W2, int);                                           \
  struct W8 P(r_w8)(int, struct W3);                                           \
  struct W12 P(r_w12)(int);                                                    \
  struct N3 P(r_n3)(struct W1, struct W2);

#define RUNG4_T(n) t_##n
#define RUNG4_D(n) d_##n
RUNG4_PROTOS(RUNG4_T)
RUNG4_PROTOS(RUNG4_D)
#endif // RUNG4_TYPES

// ---- arguments ---------------------------------------------------------------

unsigned PFX(a_w1)(struct W1 s, int k) { return HW(s, 1) * 7 + k; }
unsigned PFX(a_w2)(int k, struct W2 s) { return HW(s, 2) * 7 + k; }
unsigned PFX(a_w3)(struct W3 s, int k) { return HW(s, 3) * 7 + k; }
unsigned PFX(a_iw3i)(int a, struct W3 s, int b) {
  return (HW(s, a) * 7 + b) ^ a;
}
unsigned PFX(a_w4)(struct W4 s, struct W4 t) { return HW(t, HW(s, 4)); }
unsigned PFX(a_w5)(struct W5 s, int a, int b) { return HW(s, a) * 9 + b; }
unsigned PFX(a_w6)(struct W6 s, int a) { return HW(s, a); }
unsigned PFX(a_w7)(struct W7 s, int a) { return HW(s, a); }
unsigned PFX(a_w8)(int a, struct W8 s, int b) { return HW(s, a) * 11 + b; }
unsigned PFX(a_w12)(struct W12 s, int a) { return HW(s, a); }
unsigned PFX(a_strad3)(int a, int b, int c, int d, int e, struct W3 s) {
  return HW(s, a + 2 * b + 3 * c + 5 * d + 7 * e);
}
unsigned PFX(a_strad2)(int a, int b, int c, int d, int e, struct W2 s, int f) {
  return HW(s, a + 2 * b + 3 * c + 5 * d + 7 * e) * 13 + f;
}
unsigned PFX(a_w3w3)(struct W3 s, struct W3 t, int k) {
  return HW(t, HW(s, k));
}
unsigned PFX(a_w2x4)(struct W2 a, struct W2 b, struct W2 c, struct W2 d) {
  return HW(d, HW(c, HW(b, HW(a, 5))));
}
unsigned PFX(a_narrow)(struct C1 a, struct C3 b, struct C5 c, struct C9 d,
                       struct H3 e, struct CI f) {
  unsigned h = HC(d, HC(c, HC(b, HC(a, 6))));
  h = hs(e.s, 3, h);
  return (h * 17 + (unsigned char)f.c) * 19 + f.i;
}
unsigned PFX(a_ll)(int k, struct LL s, struct ILL t, long long v) {
  return hl(v, hl(t.l, hl(s.l, k) * 23 + t.i));
}
unsigned PFX(a_dd)(struct DD s, int k, struct FI t) {
  return hf(t.f, hd(s.d, k)) * 29 + t.i;
}
unsigned PFX(a_un)(union U u, struct N3 n, char c, short h) {
  return (HW(n.b, HW(n.a, u.i)) * 3 + (unsigned char)c) * 5 + (unsigned)(int)h;
}
unsigned PFX(a_mix)(char c, struct W2 s, short h, long long v, struct W1 t,
                    int z) {
  return hl(v, HW(t, HW(s, (unsigned char)c) + (unsigned)(int)h)) + z;
}
// A callee may change its own copy; the caller's must not move.
unsigned PFX(a_mod)(struct W3 s, struct C5 c) {
  s.a[1] += 1000;
  c.c[4] ^= 0x55;
  return HC(c, HW(s, 8));
}

unsigned PFX(a_w40)(int a, struct W40 s, int b) { return HW(s, a) * 3 + b; }

// ---- returns -----------------------------------------------------------------

struct W1 PFX(r_w1)(int x) { struct W1 s; FILL(s, x); return s; }
struct W2 PFX(r_w2)(int x, int y) { struct W2 s; FILL(s, x * 3 + y); return s; }
struct C3 PFX(r_c3)(int x) { struct C3 s; FILL(s, x); return s; }
struct C5 PFX(r_c5)(int x) { struct C5 s; FILL(s, x); return s; }
struct H3 PFX(r_h3)(int x) { struct H3 s; FILL(s, x); return s; }
struct CI PFX(r_ci)(int x) { struct CI s; s.c = (char)x; s.i = x * 77; return s; }
struct LL PFX(r_ll)(long long x) { struct LL s; s.l = x * 3 + 1; return s; }
struct DD PFX(r_dd)(int x, int y) {
  union { double d; unsigned w[2]; } u;
  struct DD s;
  u.w[0] = x; u.w[1] = y;
  s.d = u.d;
  return s;
}
union U PFX(r_u)(int x) { union U u; u.i = x * 5; return u; }
struct W3 PFX(r_w3)(int x) { struct W3 s; FILL(s, x); return s; }
struct W4 PFX(r_w4)(struct W2 s, int k) {
  struct W4 r;
  r.a[0] = s.a[1]; r.a[1] = k; r.a[2] = s.a[0]; r.a[3] = s.a[0] ^ k;
  return r;
}
struct W8 PFX(r_w8)(int x, struct W3 s) {
  struct W8 r;
  FILL(r, x);
  r.a[2] = s.a[0]; r.a[5] = s.a[2]; r.a[7] = s.a[1];
  return r;
}
struct W12 PFX(r_w12)(int x) { struct W12 s; FILL(s, x); return s; }
struct W40 PFX(r_w40)(int x, struct W40 s) {
  s.a[x & 31] ^= x;
  s.a[39] += 1;
  return s;
}
struct N3 PFX(r_n3)(struct W1 a, struct W2 b) {
  struct N3 n;
  n.a = a; n.b.a[0] = b.a[1]; n.b.a[1] = b.a[0];
  return n;
}

// ---- callers of the other compiler's copy --------------------------------------

unsigned PFX(c_args)(unsigned seed, int which) {
  struct W1 w1; struct W2 w2, w2b, w2c, w2d; struct W3 w3, w3b; struct W4 w4, w4b;
  struct W5 w5; struct W6 w6; struct W7 w7; struct W8 w8; struct W12 w12;
  struct C1 c1; struct C3 c3; struct C5 c5; struct C9 c9; struct H3 h3;
  struct CI ci; struct LL ll; struct ILL ill; struct DD dd; struct FI fi;
  union U u; struct N3 n3; struct W40 w40;
  unsigned r;
  int k = (int)(seed >> 3);
  FILL(w1, seed + 1); FILL(w2, seed + 2); FILL(w2b, seed + 3); FILL(w2c, seed + 4);
  FILL(w2d, seed + 5); FILL(w3, seed + 6); FILL(w3b, seed + 7); FILL(w4, seed + 8);
  FILL(w4b, seed + 9); FILL(w5, seed + 10); FILL(w6, seed + 11); FILL(w7, seed + 12);
  FILL(w8, seed + 13); FILL(w12, seed + 14); FILL(c1, seed + 15); FILL(c3, seed + 16);
  FILL(c5, seed + 17); FILL(c9, seed + 18); FILL(h3, seed + 19);
  ci.c = (char)seed; ci.i = (int)(seed * 3);
  FILL(ll, seed + 20); ill.i = (int)seed; FILL(ill.l, seed + 21);
  FILL(dd, seed + 22); FILL(fi.f, seed + 23); fi.i = k;
  FILL(u, seed + 24); FILL(n3, seed + 25); FILL(w40, seed + 26);
  switch (which) {
  case 0: return OTHER(a_w1)(w1, k);
  case 1: return OTHER(a_w2)(k, w2);
  case 2: return OTHER(a_w3)(w3, k);
  case 3: return OTHER(a_iw3i)(k, w3, -k);
  case 4: return OTHER(a_w4)(w4, w4b);
  case 5: return OTHER(a_w5)(w5, k, 99);
  case 6: return OTHER(a_w6)(w6, k);
  case 7: return OTHER(a_w7)(w7, k);
  case 8: return OTHER(a_w8)(k, w8, 3);
  case 9: return OTHER(a_w12)(w12, k);
  case 10: return OTHER(a_strad3)(k, 2, 3, 4, 5, w3);
  case 11: return OTHER(a_strad2)(1, k, 3, 4, 5, w2, 77);
  case 12: return OTHER(a_w3w3)(w3, w3b, k);
  case 13: return OTHER(a_w2x4)(w2, w2b, w2c, w2d);
  case 14: return OTHER(a_narrow)(c1, c3, c5, c9, h3, ci);
  case 15: return OTHER(a_ll)(k, ll, ill, ((long long)k << 20) - 7);
  case 16: return OTHER(a_dd)(dd, k, fi);
  case 17: return OTHER(a_un)(u, n3, (char)(seed >> 8), (short)(seed >> 5));
  case 18: return OTHER(a_mix)((char)seed, w2, (short)-k, ((long long)k << 33) + seed, w1, 5);
  case 19:
    r = OTHER(a_mod)(w3, c5);
    return HC(c5, HW(w3, r));
  case 20: return OTHER(a_w40)(k, w40, 4);
  case 21: { struct W40 s = OTHER(r_w40)(k, w40); return HW(s, HW(w40, 16)); }
  default: return 0;
  }
}

unsigned PFX(c_rets)(unsigned seed, int which) {
  int k = (int)(seed >> 3);
  struct W2 w2; struct W3 w3; struct W1 w1;
  FILL(w1, seed + 1); FILL(w2, seed + 2); FILL(w3, seed + 3);
  switch (which) {
  case 0: { struct W1 s = OTHER(r_w1)(k); return HW(s, 1); }
  case 1: { struct W2 s = OTHER(r_w2)(k, 9); return HW(s, 2); }
  case 2: { struct C3 s = OTHER(r_c3)(k); return HC(s, 3); }
  case 3: { struct C5 s = OTHER(r_c5)(k); return HC(s, 4); }
  case 4: { struct H3 s = OTHER(r_h3)(k); return hs(s.s, 3, 5); }
  case 5: { struct CI s = OTHER(r_ci)(k); return (unsigned char)s.c * 3u + s.i; }
  case 6: { struct LL s = OTHER(r_ll)(((long long)k << 21) + seed); return hl(s.l, 7); }
  case 7: { struct DD s = OTHER(r_dd)(k, (int)seed); return hd(s.d, 8); }
  case 8: { union U s = OTHER(r_u)(k); return (unsigned)s.i + (unsigned char)s.c[1]; }
  case 9: { struct W3 s = OTHER(r_w3)(k); return HW(s, 10); }
  case 10: { struct W4 s = OTHER(r_w4)(w2, k); return HW(s, 11); }
  case 11: { struct W8 s = OTHER(r_w8)(k, w3); return HW(s, 12); }
  case 12: { struct W12 s = OTHER(r_w12)(k); return HW(s, 13); }
  case 13: { struct N3 s = OTHER(r_n3)(w1, w2); return HW(s.b, HW(s.a, 14)); }
  case 14: { struct W3 s = OTHER(r_w3)(k + 1); struct W2 t = OTHER(r_w2)(k, k); return HW(s, 15) + t.a[1]; }
  default: return 0;
  }
}

// Through a function pointer the other side supplies.
unsigned PFX(c_ptr)(w3fn f, unsigned seed) {
  struct W3 w3; struct W2 w2;
  FILL(w3, seed); FILL(w2, seed + 1);
  return f(w3, (int)seed, w2);
}
unsigned PFX(a_ptr)(struct W3 s, int k, struct W2 t) { return HW(t, HW(s, k)); }
