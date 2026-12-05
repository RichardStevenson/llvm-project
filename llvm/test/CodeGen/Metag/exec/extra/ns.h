//===-- ns.h - types shared by ns.c and its driver ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
struct rgb { unsigned char r, g, b; };
struct px { struct rgb c; unsigned char a; };
struct tri { struct rgb v[3]; short tag; };
int ns_sum(const struct rgb *p, int n);
struct px ns_mk(struct rgb c, int a);
int ns_get(int k, struct px p, int m);
void ns_fill(struct tri *t, int v);
struct tri ns_tri(struct tri t);
unsigned ns_size(int which);
