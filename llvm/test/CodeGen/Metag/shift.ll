; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Shifts and sign extension of the low byte and word.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _shl:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @shl(i32 %a, i32 %b) {
  %r = shl i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _lshr:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  LSR{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @lshr(i32 %a, i32 %b) {
  %r = lshr i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _ashr:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  ASR{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @ashr(i32 %a, i32 %b) {
  %r = ashr i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _shli:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, #7
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @shli(i32 %a) {
  %r = shl i32 %a, 7
  ret i32 %r
}
; CHECK-LABEL: _sext8:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  XSDB{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sext8(i32 %a) {
  %t = trunc i32 %a to i8
  %r = sext i8 %t to i32
  ret i32 %r
}
; CHECK-LABEL: _sext16:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  XSDW{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sext16(i32 %a) {
  %t = trunc i32 %a to i16
  %r = sext i16 %t to i32
  ret i32 %r
}
