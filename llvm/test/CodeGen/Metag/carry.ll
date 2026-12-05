; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; 64-bit addition and subtraction: ADDS/SUBS on the low words, then the high
; words with ADDCS/SUBCS #1 for the carry or borrow.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; CHECK-LABEL: _add64:
; CHECK:       ADDS{{[[:space:]]+}}D0Re0, D0Ar2, D0Ar4
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Ar1, D1Ar3
; CHECK-NEXT:  ADDCS{{[[:space:]]+}}D1Re0, D1Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @add64(i64 %a, i64 %b) {
  %r = add i64 %a, %b
  ret i64 %r
}

; CHECK-LABEL: _sub64:
; CHECK:       SUBS{{[[:space:]]+}}D0Re0, D0Ar2, D0Ar4
; CHECK-NEXT:  SUB{{[[:space:]]+}}D1Re0, D1Ar1, D1Ar3
; CHECK-NEXT:  SUBCS{{[[:space:]]+}}D1Re0, D1Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @sub64(i64 %a, i64 %b) {
  %r = sub i64 %a, %b
  ret i64 %r
}

; A small constant goes in the instruction.
; CHECK-LABEL: _inc64:
; CHECK:       ADDS{{[[:space:]]+}}D0Re0, D0Ar2, #5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D1Ar1
; CHECK-NEXT:  ADDCS{{[[:space:]]+}}D1Re0, D1Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @inc64(i64 %a) {
  %r = add i64 %a, 5
  ret i64 %r
}

; A larger one is made in a register first.
; CHECK-LABEL: _addk64:
; CHECK:       MOVT{{[[:space:]]+}}D0Re0, #35243
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #52719
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Re0, #291
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Re0, #17767
; CHECK-NEXT:  ADDS{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Ar1, D1Re0
; CHECK-NEXT:  ADDCS{{[[:space:]]+}}D1Re0, D1Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @addk64(i64 %a) {
  %r = add i64 %a, 81985529216486895
  ret i64 %r
}
