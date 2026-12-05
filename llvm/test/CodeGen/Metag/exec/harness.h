//===-- harness.h - reporting interface of the Metag execution tests -*- C -*- ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef METAG_EXEC_HARNESS_H
#define METAG_EXEC_HARNESS_H

#ifdef HOST_BUILD
/* The same test built for the host prints what the target reports. */
#include <stdio.h>
static inline void report(unsigned tag, unsigned value) {
  printf("%08x %08x\n", tag, value);
}
#else
#ifndef REPORT_PORT
#error "define REPORT_PORT: the address of the emulator's report port"
#endif
static __inline__ void report(unsigned tag, unsigned value) {
  volatile unsigned *port = (volatile unsigned *)REPORT_PORT;
  port[0] = tag;
  port[1] = value;
}
#ifdef __cplusplus
extern "C" {
#endif
unsigned ticks(void);
void spin(unsigned n);
#ifdef __cplusplus
}
#endif
#endif

#endif /* METAG_EXEC_HARNESS_H */
