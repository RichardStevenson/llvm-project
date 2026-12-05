; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Compare and branch, select and setcc through branches, a counted loop.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _max:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  BLE{{[[:space:]]+}}.LBB0_2
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT: .LBB0_2:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @max(i32 %a, i32 %b) {
  %c = icmp sgt i32 %a, %b
  br i1 %c, label %t, label %f
t:
  ret i32 %a
f:
  ret i32 %b
}
; CHECK-LABEL: _umin:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  BLO{{[[:space:]]+}}.LBB1_2
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT: .LBB1_2:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @umin(i32 %a, i32 %b) {
  %c = icmp ult i32 %a, %b
  %r = select i1 %c, i32 %a, i32 %b
  ret i32 %r
}
; CHECK-LABEL: _iszero:
; CHECK:       MOV{{[[:space:]]+}}D0Ar2, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Ar2, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB2_2
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT: .LBB2_2:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @iszero(i32 %a) {
  %c = icmp eq i32 %a, 0
  %r = zext i1 %c to i32
  ret i32 %r
}
; CHECK-LABEL: _count:
; CHECK:       MOV{{[[:space:]]+}}D0Ar2, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #0
; CHECK-NEXT: .LBB3_1:
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D0Re0, D0Ar4
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Ar4, D0Ar4, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Ar2, D0Ar4
; CHECK-NEXT:  BNE{{[[:space:]]+}}.LBB3_1
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @count(i32 %n) {
entry:
  br label %loop
loop:
  %i = phi i32 [ 0, %entry ], [ %i1, %loop ]
  %s = phi i32 [ 0, %entry ], [ %s1, %loop ]
  %s1 = add i32 %s, %i
  %i1 = add i32 %i, 1
  %c = icmp ne i32 %i1, %n
  br i1 %c, label %loop, label %done
done:
  ret i32 %s1
}
