; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Signed MIN and MAX: the three registers in one unit (D0 here), no
; immediate form.  Unsigned ones are still a compare and a conditional move.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; CHECK-LABEL: _smin:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MIN{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @smin(i32 %a, i32 %b) {
  %c = icmp slt i32 %a, %b
  %r = select i1 %c, i32 %a, i32 %b
  ret i32 %r
}

; CHECK-LABEL: _smax:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MAX{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @smax(i32 %a, i32 %b) {
  %c = icmp sgt i32 %a, %b
  %r = select i1 %c, i32 %a, i32 %b
  ret i32 %r
}

; The 16-bit clamp of the mixer.
; CHECK-LABEL: _clamp16:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #32767
; CHECK-NEXT:  MIN{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #-32768
; CHECK-NEXT:  MAX{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @clamp16(i32 %a) {
  %lo = call i32 @llvm.smin.i32(i32 %a, i32 32767)
  %r = call i32 @llvm.smax.i32(i32 %lo, i32 -32768)
  ret i32 %r
}

; CHECK-LABEL: _umin:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  MOVHS{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @umin(i32 %a, i32 %b) {
  %r = call i32 @llvm.umin.i32(i32 %a, i32 %b)
  ret i32 %r
}

declare i32 @llvm.smin.i32(i32, i32)
declare i32 @llvm.smax.i32(i32, i32)
declare i32 @llvm.umin.i32(i32, i32)
