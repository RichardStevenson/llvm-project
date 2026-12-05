; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Loops: the shapes of the speed kernels, kept short.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; A counted loop whose count is also used: no overflow intrinsic is formed,
; so the exit test is a compare and a branch, not a truth value built by a
; branch around a copy and compared again.
; CHECK-LABEL: _mul32:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB0_1
; CHECK:       MOV{{[[:space:]]+}}D0Ar2, #1
; CHECK-NEXT:  NEG{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Re0, #40503
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Re0, #31153
; CHECK-NEXT: .LBB0_3:
; CHECK:       MOV{{[[:space:]]+}}D0Ar4, D0Ar2
; CHECK-NEXT:  MULD{{[[:space:]]+}}D0Ar2, D0Ar4, D1Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D1Ar1, D1Ar1, #1
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Ar2, D0Ar2, D1Ar1
; CHECK-NEXT:  ADDS{{[[:space:]]+}}D0Re0, D0Re0, #1
; CHECK-NEXT:  BNE{{[[:space:]]+}}.LBB0_3
; CHECK:       MOVT{{[[:space:]]+}}D1Re0, #40503
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Re0, #31153
; CHECK-NEXT:  MULD{{[[:space:]]+}}D1Re0, D0Ar4, D1Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D1Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT: .LBB0_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @mul32(i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %x = phi i32 [ %add, %body ], [ 1, %entry ]
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %dec = add i32 %i, -1
  %mul = mul i32 %x, -1640531535
  %add = add i32 %mul, %dec
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  %r = phi i32 [ 1, %entry ], [ %add, %body ]
  ret i32 %r
}
