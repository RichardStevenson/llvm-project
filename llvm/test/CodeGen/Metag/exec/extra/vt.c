//===-- vt.c - extra execution test: add-compare-select steps, decision bits, far offsets, absolute values ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
// One step of a 64-state trellis: state k of the new metrics takes the larger
// of two sums from old states k/2 and k/2 + 32; a decision bit records which.
static inline unsigned acs(const int *p, int *q, int k, int m, unsigned bits) {
  int x = p[k] + m, y = p[k + 32] - m, u = p[k] - m, v = p[k + 32] + m;
  bits <<= 2;
  if (y > x) { x = y; bits |= 1u; }
  if (v > u) { u = v; bits |= 2u; }
  q[2 * k] = x;
  q[2 * k + 1] = u;
  return bits;
}
#define ACS8(k, h) \
  h = acs(p, q, k, g[(k) & 3], h); h = acs(p, q, k + 1, g[((k) + 1) & 3], h); \
  h = acs(p, q, k + 2, g[((k) + 2) & 3], h); h = acs(p, q, k + 3, g[((k) + 3) & 3], h); \
  h = acs(p, q, k + 4, -g[(k) & 3], h); h = acs(p, q, k + 5, -g[((k) + 1) & 3], h); \
  h = acs(p, q, k + 6, -g[((k) + 2) & 3], h); h = acs(p, q, k + 7, -g[((k) + 3) & 3], h)
unsigned trellis(const signed char *in, unsigned n, unsigned *out, int *last) {
  int s0[64], s1[64], g[4];
  int *p = s0, *q = s1, *t;
  unsigned i, k;
  for (k = 0; k < 64; k++) s0[k] = k ? -100000 : 0;
  for (i = 0; i < n; i++, in += 3) {
    unsigned h0 = 0, h1 = 0;
    g[0] = in[0] + in[1] + in[2]; g[1] = in[0] - in[1] + in[2];
    g[2] = in[0] + in[1] - in[2]; g[3] = in[0] - in[1] - in[2];
    ACS8(0, h0); ACS8(8, h0); ACS8(16, h1); ACS8(24, h1);
    out[2 * i] = h0;
    out[2 * i + 1] = h1;
    t = p; p = q; q = t;
  }
  for (k = 0; k < 64; k++) last[k] = p[k];
  return p[0];
}
// Truth values added, subtracted, ORed and XORed into running values.
unsigned truths(const int *a, const int *b, unsigned n) {
  unsigned bits = 0, lt = 0, ge = 0, eq = 0, i;
  for (i = 0; i < n; i++) {
    bits = bits << 1 | (a[i] > b[i]);
    lt += a[i] < b[i];
    ge -= (unsigned)a[i] >= (unsigned)b[i];
    eq ^= (a[i] & 7) == (b[i] & 7);
    if (a[i] & 1) bits |= 0x80u;
    if (b[i] < 0) lt += 37;
    if (a[i] > 1000) eq ^= 0x55u;
  }
  return bits * 7 + lt * 3 + ge + eq;
}
// Accesses 128 to 2000 bytes past a pointer.
struct far { int head[40]; short mid[600]; unsigned char tail[900]; int end; };
int reach(struct far *f, int v) {
  f->head[33] += v;
  f->mid[500] = (short)(f->head[39] - v);
  f->tail[880] = (unsigned char)(f->mid[300] + v);
  f->end = f->head[35] + f->mid[599] + f->tail[700];
  return f->head[33] + f->mid[500] + f->tail[880] + f->end;
}
// Absolute values.
int sad(const int *a, const int *b, unsigned n) {
  int s = 0;
  unsigned i;
  for (i = 0; i < n; i++)
    s += a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];
  return s;
}
int mag(int x) { return x < 0 ? -x : x; }
