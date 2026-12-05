; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Vector operations are taken apart into scalar ones, comparisons included.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _vec_cmp:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, D1Ar1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Ar2, D0Ar4
; CHECK-NEXT:  BGT{{[[:space:]]+}}.LBB0_2
; CHECK:       MOV{{[[:space:]]+}}D0Ar2, D0Ar4
; CHECK-NEXT: .LBB0_2:
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Ar6, D0Re0
; CHECK-NEXT:  BGT{{[[:space:]]+}}.LBB0_4
; CHECK:       MOV{{[[:space:]]+}}D0Ar6, D0Re0
; CHECK-NEXT: .LBB0_4:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D0Ar6
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define <2 x i32> @vec_cmp(<2 x i32> %a, <2 x i32> %b) {
  %c = icmp sgt <2 x i32> %a, %b
  %r = select <2 x i1> %c, <2 x i32> %a, <2 x i32> %b
  ret <2 x i32> %r
}
