; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Conditional ADD, SUB, OR and XOR of a constant (0..255) into a register:
; for a truth value added or ORed in, and for a branch around one such
; operation.  A decision bit of a Viterbi butterfly is CMP and ORcc.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _or_truth:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  ORGT{{[[:space:]]+}}D1Ar3, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @or_truth(i32 %a, i32 %b, i32 %d) {
  %c = icmp sgt i32 %a, %b
  %z = zext i1 %c to i32
  %r = or i32 %d, %z
  ret i32 %r
}

; CHECK-LABEL: _add_truth:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  ADDLT{{[[:space:]]+}}D1Ar3, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @add_truth(i32 %a, i32 %b, i32 %d) {
  %c = icmp slt i32 %a, %b
  %z = zext i1 %c to i32
  %r = add i32 %d, %z
  ret i32 %r
}

; CHECK-LABEL: _sub_truth:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  SUBLO{{[[:space:]]+}}D1Ar3, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sub_truth(i32 %a, i32 %b, i32 %d) {
  %c = icmp ult i32 %a, %b
  %z = zext i1 %c to i32
  %r = sub i32 %d, %z
  ret i32 %r
}

; CHECK-LABEL: _xor_truth:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  XOREQ{{[[:space:]]+}}D1Ar3, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @xor_truth(i32 %a, i32 %b, i32 %d) {
  %c = icmp eq i32 %a, %b
  %z = zext i1 %c to i32
  %r = xor i32 %d, %z
  ret i32 %r
}

; CHECK-LABEL: _or_select:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  ORGT{{[[:space:]]+}}D1Ar3, D1Ar3, #2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @or_select(i32 %a, i32 %b, i32 %d) {
  %c = icmp sgt i32 %a, %b
  %o = or i32 %d, 2
  %r = select i1 %c, i32 %o, i32 %d
  ret i32 %r
}

; CHECK-LABEL: _add_select:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  ADDGT{{[[:space:]]+}}D1Ar3, D1Ar3, #200
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @add_select(i32 %a, i32 %b, i32 %d) {
  %c = icmp sgt i32 %a, %b
  %o = add i32 %d, 200
  %r = select i1 %c, i32 %o, i32 %d
  ret i32 %r
}

; CHECK-LABEL: _xor_select:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  XORGT{{[[:space:]]+}}D1Ar3, D1Ar3, #12
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @xor_select(i32 %a, i32 %b, i32 %d) {
  %c = icmp sgt i32 %a, %b
  %o = xor i32 %d, 12
  %r = select i1 %c, i32 %o, i32 %d
  ret i32 %r
}

; CHECK-LABEL: _or_select_far:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  BLE{{[[:space:]]+}}.LBB7_2
; CHECK:       OR{{[[:space:]]+}}D1Ar3, D1Ar3, #256
; CHECK-NEXT: .LBB7_2:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @or_select_far(i32 %a, i32 %b, i32 %d) {
  %c = icmp sgt i32 %a, %b
  %o = or i32 %d, 256
  %r = select i1 %c, i32 %o, i32 %d
  ret i32 %r
}

; One butterfly: two decision bits shifted into d.
; CHECK-LABEL: _butterfly:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0.5, D1.5
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D1Ar1]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Ar1, #128
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Re0, [D1Re0]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Ar6, D0Re0, D1Ar3
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0FrT, D1Re0, D1Ar3
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, D1Ar3
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0.5, D1Re0, D1Ar3
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Re0, [D0Ar4]
; CHECK-NEXT:  LSL{{[[:space:]]+}}D1Re0, D1Re0, #2
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0FrT, D0Ar6
; CHECK-NEXT:  ORGT{{[[:space:]]+}}D1Re0, D1Re0, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0.5, D0Re0
; CHECK-NEXT:  ORGT{{[[:space:]]+}}D1Re0, D1Re0, #2
; CHECK-NEXT:  MAX{{[[:space:]]+}}D0Ar6, D0Ar6, D0FrT
; CHECK-NEXT:  MAX{{[[:space:]]+}}D0Re0, D0Re0, D0.5
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Ar2], D0Ar6
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Ar2+#4], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Ar4], D1Re0
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @butterfly(ptr %o, ptr %w, i32 %g, ptr %dp) {
  %m0 = load i32, ptr %o
  %p1 = getelementptr i32, ptr %o, i32 32
  %m1 = load i32, ptr %p1
  %a0 = add i32 %m0, %g
  %b0 = sub i32 %m1, %g
  %a1 = sub i32 %m0, %g
  %b1 = add i32 %m1, %g
  %d = load i32, ptr %dp
  %d2 = shl i32 %d, 2
  %c0 = icmp sgt i32 %b0, %a0
  %x0 = zext i1 %c0 to i32
  %c1 = icmp sgt i32 %b1, %a1
  %x1 = select i1 %c1, i32 2, i32 0
  %e = or i32 %d2, %x0
  %f = or i32 %e, %x1
  %n0 = call i32 @llvm.smax.i32(i32 %a0, i32 %b0)
  %n1 = call i32 @llvm.smax.i32(i32 %a1, i32 %b1)
  store i32 %n0, ptr %w
  %q = getelementptr i32, ptr %w, i32 1
  store i32 %n1, ptr %q
  store i32 %f, ptr %dp
  ret void
}
declare i32 @llvm.smax.i32(i32, i32)
