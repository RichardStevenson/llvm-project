//===-- vc_main.c - driver for vc.c, built by the reference compiler ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
#include "harness.h"
#include <stdarg.h>
int sum(int n, ...) { va_list ap; int s = 0; va_start(ap, n); while (n--) s = s * 3 + va_arg(ap, int); va_end(ap); return s; }
int callsum(int a);
int main(void) { report(1, callsum(1)); return 0; }
