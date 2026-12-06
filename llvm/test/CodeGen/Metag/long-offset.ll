; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Loads and stores take a 12-bit offset scaled by the access size from
; D0Re0, D0Ar6, D1Re0 and D1Ar5, and 6 bits from other registers.  An
; address made by adding a constant goes into the access; a pointer with
; such accesses prefers those registers.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; Word 47 from the fifth argument (D1Ar5): one load, no ADD.
; CHECK-LABEL: _far_ar5:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [D1Ar5+#188]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @far_ar5(i32 %a, i32 %b, i32 %c, i32 %d, ptr %p) {
  %q = getelementptr i32, ptr %p, i32 47
  %v = load i32, ptr %q
  ret i32 %v
}

; From D1Ar1 the long form does not exist; the pointer is not moved for one
; access.
; CHECK-LABEL: _far_ar1:
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D1Ar1, #188
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @far_ar1(ptr %p) {
  %q = getelementptr i32, ptr %p, i32 47
  %v = load i32, ptr %q
  ret i32 %v
}

; A store from D0Ar6, and byte and halfword accesses.
; CHECK-LABEL: _far_store:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [A0StP+#-4]
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Ar6+#200], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D0Ar6
; CHECK-NEXT:  SETB{{[[:space:]]+}}[D1Re0+#1000], D0Re0
; CHECK-NEXT:  SETW{{[[:space:]]+}}[D0Ar6+#-1800], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @far_store(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, ptr %p, i32 %v) {
  %q = getelementptr i32, ptr %p, i32 50
  store i32 %v, ptr %q
  %r = getelementptr i8, ptr %p, i32 1000
  %t = trunc i32 %v to i8
  store i8 %t, ptr %r
  %s = getelementptr i16, ptr %p, i32 -900
  %u = trunc i32 %v to i16
  store i16 %u, ptr %s
  ret void
}

; Beyond the long field: the ADD stays.
; CHECK-LABEL: _too_far:
; CHECK:       ADD{{[[:space:]]+}}D1Ar5, D1Ar5, #8192
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D1Ar5]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @too_far(i32 %a, i32 %b, i32 %c, i32 %d, ptr %p) {
  %q = getelementptr i32, ptr %p, i32 2048
  %v = load i32, ptr %q
  ret i32 %v
}

; A loop over two arrays of 64 words read at i and i + 32 and written at
; 2i and 2i + 1 (a Viterbi step): the pointer read goes to D0Ar6, so its
; loads take no ADD.  The one written stays in D0Ar2, where the stores keep
; theirs.
; CHECK-LABEL: _step:
; CHECK:       CMP{{[[:space:]]+}}D1Ar3, #1
; CHECK-NEXT:  BHI{{[[:space:]]+}}.LBB4_2
; CHECK:       MOV{{[[:space:]]+}}D1Ar3, #1
; CHECK-NEXT: .LBB4_2:
; CHECK-NEXT:  SUB{{[[:space:]]+}}TXRPT, D1Ar3, #1
; CHECK-NEXT: .LBB4_3:
; CHECK:       MOV{{[[:space:]]+}}D0Ar6, D1Ar1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Ar6]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Re0, [D0Ar6+#128]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Ar1, [D0Ar6+#188]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar4, [D0Ar6+#60]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D1Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D1Re0, D1Ar1, D0Ar4
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Ar1, D0Ar2, #160
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, #244
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Re0], D1Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, D0Ar6
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB4_3
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define void @step(ptr %o, ptr %w, i32 %n) {
entry:
  br label %loop
loop:
  %k = phi i32 [ 0, %entry ], [ %k1, %loop ]
  %a = phi ptr [ %o, %entry ], [ %b, %loop ]
  %b = phi ptr [ %w, %entry ], [ %a, %loop ]
  %a0 = load i32, ptr %a
  %pa1 = getelementptr i32, ptr %a, i32 32
  %a1 = load i32, ptr %pa1
  %pa2 = getelementptr i32, ptr %a, i32 47
  %a2 = load i32, ptr %pa2
  %pa3 = getelementptr i32, ptr %a, i32 15
  %a3 = load i32, ptr %pa3
  %s0 = add i32 %a0, %a1
  %s1 = sub i32 %a2, %a3
  %pb0 = getelementptr i32, ptr %b, i32 40
  store i32 %s0, ptr %pb0
  %pb1 = getelementptr i32, ptr %b, i32 61
  store i32 %s1, ptr %pb1
  %k1 = add i32 %k, 1
  %c = icmp ult i32 %k1, %n
  br i1 %c, label %loop, label %exit
exit:
  ret void
}
