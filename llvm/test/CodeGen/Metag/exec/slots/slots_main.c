//===-- slots_main.c - records the argument registers and stack words at a call ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Driver for the callers slots.py generates.  spy() is entered through a
// pointer with every kind of argument list; it stores the six argument
// registers and the 24 words below the stack pointer, and dump() reports
// them.

#include "harness.h"

unsigned spybuf[32];
void run(void);
extern void spy(void);
void *volatile spyp = (void *)spy;

__asm__("\t.text\n\t.global _spy\n_spy:\n"
        "\tMOVT D0Re0, #HI(_spybuf)\n\tADD D0Re0, D0Re0, #LO(_spybuf)\n"
        "\tSETD [D0Re0], D1Ar1\n\tSETD [D0Re0+#4], D0Ar2\n"
        "\tSETD [D0Re0+#8], D1Ar3\n\tSETD [D0Re0+#12], D0Ar4\n"
        "\tSETD [D0Re0+#16], D1Ar5\n\tSETD [D0Re0+#20], D0Ar6\n"
        "\tMOV D0Ar2, A0StP\n\tMOV D0Ar4, #24\n\tADD D0Re0, D0Re0, #24\n"
        "1:\tSUB D0Ar2, D0Ar2, #4\n\tGETD D0Ar6, [D0Ar2]\n"
        "\tSETD [D0Re0], D0Ar6\n\tADD D0Re0, D0Re0, #4\n"
        "\tSUB D0Ar4, D0Ar4, #1\n\tCMP D0Ar4, #0\n\tBNE 1b\n\tMOV PC, D1RtP\n");

void dump(int t) {
  int i;
  for (i = 0; i < 30; i++)
    report(0x60000000u + t * 256 + i, spybuf[i]);
}

int main(void) {
  run();
  return 0;
}
