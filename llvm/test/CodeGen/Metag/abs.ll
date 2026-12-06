; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; ABS for an absolute value (source and destination in D0), in place of NEG
; and MAX.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare i32 @llvm.abs.i32(i32, i1)

; CHECK-LABEL: _iabs:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  ABS{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @iabs(i32 %a) {
  %r = call i32 @llvm.abs.i32(i32 %a, i1 false)
  ret i32 %r
}

; The C idiom x < 0 ? -x : x, from a D1 argument.
; CHECK-LABEL: _cabs:
; CHECK:       ABS{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @cabs(i32 %a, i32 %b) {
  %n = sub i32 0, %b
  %c = icmp slt i32 %b, 0
  %r = select i1 %c, i32 %n, i32 %b
  %s = add i32 %r, %a
  ret i32 %s
}

; Sum of absolute differences.
; CHECK-LABEL: _sad:
; CHECK:       CMP{{[[:space:]]+}}D1Ar3, #1
; CHECK-NEXT:  BHI{{[[:space:]]+}}.LBB2_2
; CHECK:       MOV{{[[:space:]]+}}D1Ar3, #1
; CHECK-NEXT: .LBB2_2:
; CHECK-NEXT:  SUB{{[[:space:]]+}}TXRPT, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT: .LBB2_3:
; CHECK:       GETD{{[[:space:]]+}}D1Re0, [D1Ar1+#4++]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar4, [D0Ar2+#4++]
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Ar4, D1Re0, D0Ar4
; CHECK-NEXT:  ABS{{[[:space:]]+}}D0Ar4, D0Ar4
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D0Ar4
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB2_3
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sad(ptr %p, ptr %q, i32 %n) {
entry:
  br label %loop
loop:
  %i = phi i32 [ 0, %entry ], [ %i1, %loop ]
  %acc = phi i32 [ 0, %entry ], [ %acc1, %loop ]
  %pp = getelementptr i32, ptr %p, i32 %i
  %qq = getelementptr i32, ptr %q, i32 %i
  %x = load i32, ptr %pp
  %y = load i32, ptr %qq
  %d = sub i32 %x, %y
  %a = call i32 @llvm.abs.i32(i32 %d, i1 true)
  %acc1 = add i32 %acc, %a
  %i1 = add i32 %i, 1
  %c = icmp ult i32 %i1, %n
  br i1 %c, label %loop, label %exit
exit:
  ret i32 %acc1
}
