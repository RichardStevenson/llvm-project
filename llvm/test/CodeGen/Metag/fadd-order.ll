; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; In a soft-float accumulation x = k + x the running value goes to the first
; argument of ___adddf3/___addsf3, which exchange their operands when the
; first has the smaller exponent.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s
; RUN: llc -mtriple=metag -O2 -metag-fadd-order=0 < %s | FileCheck %s --check-prefix=OFF

; CHECK-LABEL: _acc:
; CHECK:       MOV D0Ar2, D0Re0
; CHECK-NEXT:  MOV D1Ar1, D1Re0
; CHECK:       CALLR D1RtP, ___adddf3
; OFF-LABEL:   _acc:
; OFF:         MOV D0Ar4, D0Re0
; OFF-NEXT:    MOV D1Ar3, D1Re0
; OFF-NEXT:    CALLR D1RtP, ___adddf3

; CHECK-LABEL: _accf:
; CHECK:       MOV D1Ar1, D0Re0
; CHECK:       CALLR D1RtP, ___addsf3
; OFF-LABEL:   _accf:
; OFF:         MOV D0Ar2, D0Re0
; OFF-NEXT:    CALLR D1RtP, ___addsf3

define double @acc(double %k, i32 %n) {
entry:
  br label %loop
loop:
  %x = phi double [ 1.0, %entry ], [ %a, %loop ]
  %i = phi i32 [ 0, %entry ], [ %i1, %loop ]
  %a = fadd double %k, %x
  %i1 = add i32 %i, 1
  %c = icmp ult i32 %i1, %n
  br i1 %c, label %loop, label %exit
exit:
  ret double %a
}

define float @accf(float %k, i32 %n) {
entry:
  br label %loop
loop:
  %x = phi float [ 1.0, %entry ], [ %a, %loop ]
  %i = phi i32 [ 0, %entry ], [ %i1, %loop ]
  %a = fadd float %k, %x
  %i1 = add i32 %i, 1
  %c = icmp ult i32 %i1, %n
  br i1 %c, label %loop, label %exit
exit:
  ret float %a
}
