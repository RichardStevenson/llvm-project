//===-- ly.c - sizes, alignments, offsets and signedness the two compilers must agree on ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include <stddef.h>
#define SA(T) sizeof(T), __alignof__(T)
struct c { char c; };
struct cs { char c; short s; };
struct sc { short s; char c; };
struct c3 { char c[3]; };
struct cl { char c; long long l; };
struct lc { long long l; char c; };
struct cd { char c; double d; };
struct cf { char c; float f; };
struct cp { char c; void *p; };
union ucd { char c; double d; };
struct bf { unsigned a : 3; int b : 17; unsigned c : 20; char d; };
struct bl { long long a : 40; int b : 5; };
struct bz { char a : 3; int : 0; char b : 3; };
struct bs { char c; short b : 9; };
struct pk { char c; int i; } __attribute__((packed));
struct al { char c; } __attribute__((aligned(8)));
struct nest { char c; struct cl n; char d; };
struct arr { char c; short a[3]; long long l[1]; };
struct pc { char c; } __attribute__((packed));
struct ps { short s; char c; } __attribute__((packed));
#pragma pack(1)
struct p1c { char c; };
struct p1 { char c; int i; };
#pragma pack(2)
struct p2 { char c; int i; };
#pragma pack()
union uc { char c; };
struct hp { struct pc p; };
struct hc { struct c a; char d; };
struct h3 { struct c3 a; char d; };
struct a2 { char c; } __attribute__((aligned(2)));
struct fl { char n; char tail[]; };
struct em { };
struct ac { struct c a[3]; };
typedef struct c tc;
enum e1 { E1A };
enum e2 { E2A = -1, E2B = 70000 };
enum e3 { E3A = 200 };
struct sb { int b : 3; };

static const unsigned tab[] = {
  SA(char), SA(short), SA(int), SA(long), SA(long long), SA(float), SA(double),
  SA(long double), SA(void *), SA(_Bool), sizeof(L'a'), sizeof(sizeof(int)),
  sizeof((char *)0 - (char *)0), SA(enum e1), SA(enum e2), SA(enum e3),
  SA(_Complex float), SA(_Complex double), SA(void (*)(void)),
  SA(struct c), SA(struct cs), SA(struct sc), SA(struct c3), SA(struct cl),
  SA(struct lc), SA(struct cd), SA(struct cf), SA(struct cp), SA(union ucd),
  SA(struct bf), SA(struct bl), SA(struct bz), SA(struct bs), SA(struct pk),
  SA(struct al), SA(struct nest), SA(struct arr), SA(struct sb),
  SA(struct pc), SA(struct ps), SA(struct p1c), SA(struct p1), SA(struct p2),
  SA(union uc), SA(struct hp), SA(struct hc), SA(struct h3), SA(struct a2),
  SA(struct fl), SA(struct em), SA(struct ac), SA(tc[5]),
  offsetof(struct hc, d), offsetof(struct h3, d), offsetof(struct p2, i),
  offsetof(struct p1, i),
  offsetof(struct cs, s), offsetof(struct cl, l), offsetof(struct cd, d),
  offsetof(struct cf, f), offsetof(struct bf, d),
  offsetof(struct pk, i), offsetof(struct nest, n), offsetof(struct nest, d),
  offsetof(struct arr, a), offsetof(struct arr, l),
  (char)-1 < 0, (__WCHAR_TYPE__)-1 < 0, (enum e1)-1 < 0, (enum e3)-1 < 0,
  sizeof('a'), sizeof(1 ? (char)0 : (short)0), sizeof(1.0f + 1), sizeof(1L << 40 >> 39),
};

unsigned ly_count(void) { return sizeof(tab) / sizeof(tab[0]); }
unsigned ly(unsigned i) {
  struct sb s;
  union { struct bf f; unsigned w[2]; } u;
  union { struct bl f; unsigned w[2]; } v;
  if (i < sizeof(tab) / sizeof(tab[0]))
    return tab[i];
  s.b = -1;
  u.w[0] = u.w[1] = 0; u.f.a = 5; u.f.b = -3; u.f.c = 0xabcde; u.f.d = 0x5a;
  v.w[0] = v.w[1] = 0; v.f.a = -2; v.f.b = 9;
  switch (i - sizeof(tab) / sizeof(tab[0])) {
  case 0: return s.b < 0;
  case 1: return u.w[0];
  case 2: return u.w[1];
  case 3: return v.w[0];
  case 4: return v.w[1];
  }
  return 0;
}
