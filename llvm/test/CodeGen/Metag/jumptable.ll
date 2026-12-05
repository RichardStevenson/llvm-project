; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; A dense switch becomes a jump table: a range check, the entry loaded from
; table + 4 * index, and MOV PC.  The table holds block addresses in
; read-only data.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; CHECK-LABEL: _sw:
; CHECK:       CMP D1Ar1, #5
; CHECK-NEXT:  BHI
; CHECK:       LSL
; CHECK-NEXT:  MOVT [[T:D[01][A-Za-z0-9.]+]], #HI([[JT:LJTI0_0]])
; CHECK-NEXT:  ADD [[T]], [[T]], #LO([[JT]])
; CHECK:       GETD [[D:D[01][A-Za-z0-9.]+]], {{\[}}[[T]]+{{D[01][A-Za-z0-9.]+}}{{\]}}
; CHECK-NEXT:  MOV PC, [[D]]
; CHECK:       .section .rodata
; CHECK:       [[JT]]:
; CHECK-NEXT:  .long .LBB0_2
define i32 @sw(i32 %x, i32 %a) {
entry:
  switch i32 %x, label %def [
    i32 0, label %c0
    i32 1, label %c1
    i32 2, label %c2
    i32 3, label %c3
    i32 4, label %c4
    i32 5, label %c5
  ]
c0:
  %r0 = add i32 %a, 7
  ret i32 %r0
c1:
  %r1 = mul i32 %a, 3
  ret i32 %r1
c2:
  %r2 = xor i32 %a, 99
  ret i32 %r2
c3:
  %r3 = shl i32 %a, 5
  ret i32 %r3
c4:
  %r4 = sub i32 11, %a
  ret i32 %r4
c5:
  %r5 = or i32 %a, 1024
  ret i32 %r5
def:
  ret i32 0
}

; A sparse switch stays a chain of compares.
; CHECK-LABEL: _sparse:
; CHECK-NOT:   MOV PC, D0
; CHECK-NOT:   JTI
; CHECK:       MOV PC, D1RtP
define i32 @sparse(i32 %x) {
entry:
  switch i32 %x, label %def [
    i32 1, label %a
    i32 1000, label %b
    i32 100000, label %c
    i32 10000000, label %d
  ]
a:
  ret i32 3
b:
  ret i32 5
c:
  ret i32 8
d:
  ret i32 13
def:
  ret i32 0
}
