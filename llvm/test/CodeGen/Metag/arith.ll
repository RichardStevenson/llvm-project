; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Integer arithmetic and logic in the D0 unit; D1 arguments are moved across first.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _add:
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @add(i32 %a, i32 %b) {
  %r = add i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _sub:
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sub(i32 %a, i32 %b) {
  %r = sub i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _logic:
; CHECK:       AND{{[[:space:]]+}}D0Re0, D1Ar1, D0Ar2
; CHECK-NEXT:  OR{{[[:space:]]+}}D0Re0, D0Re0, #4096
; CHECK-NEXT:  XOR{{[[:space:]]+}}D0Re0, D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @logic(i32 %a, i32 %b) {
  %x = and i32 %a, %b
  %y = or i32 %x, 4096
  %z = xor i32 %y, %a
  ret i32 %z
}
; CHECK-LABEL: _mul:
; CHECK:       MULD{{[[:space:]]+}}D0Re0, D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @mul(i32 %a, i32 %b) {
  %r = mul i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _addimm:
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D1Ar1, #100
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @addimm(i32 %a) {
  %r = add i32 %a, 100
  ret i32 %r
}
; CHECK-LABEL: _subimm:
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D1Ar1, #100
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @subimm(i32 %a) {
  %r = add i32 %a, -100
  ret i32 %r
}
; CHECK-LABEL: _neg:
; CHECK:       NEG{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @neg(i32 %a) {
  %r = sub i32 0, %a
  ret i32 %r
}
; CHECK-LABEL: _not:
; CHECK:       XOR{{[[:space:]]+}}D1Ar1, D1Ar1, #-1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @not(i32 %a) {
  %r = xor i32 %a, -1
  ret i32 %r
}
