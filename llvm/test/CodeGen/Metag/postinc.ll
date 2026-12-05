; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Post-increment loads and stores: [Rb+#inc++] moves the base on after the
; access by -32..31 times the access size ([Rb++] and [Rb--] for one).
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; Words in, words out, one each a turn.
; CHECK-LABEL: _copyw:
; CHECK:       CMP{{[[:space:]]+}}D1Ar3, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB0_3
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}TXRPT, D0Re0
; CHECK-NEXT: .LBB0_2:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [D0Ar2+#4++]
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#4++], D0Re0
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB0_2
; CHECK-NEXT: .LBB0_3:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @copyw(ptr %d, ptr %s, i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %pd = phi ptr [ %nd, %body ], [ %d, %entry ]
  %ps = phi ptr [ %ns, %body ], [ %s, %entry ]
  %v = load i32, ptr %ps
  store i32 %v, ptr %pd
  %nd = getelementptr inbounds i8, ptr %pd, i32 4
  %ns = getelementptr inbounds i8, ptr %ps, i32 4
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  ret void
}

; Halfwords, sign-extended, read backwards; bytes written two apart.
; CHECK-LABEL: _narrow:
; CHECK:       CMP{{[[:space:]]+}}D1Ar3, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB1_1
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D1Ar3, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}TXRPT, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT: .LBB1_3:
; CHECK:       GETW{{[[:space:]]+}}D0Ar4, [D0Ar2+#-2++]
; CHECK-NEXT:  XSDW{{[[:space:]]+}}D0Ar4, D0Ar4
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D0Ar4
; CHECK-NEXT:  SETB{{[[:space:]]+}}[D1Ar1+#2++], D0Re0
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB1_3
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT: .LBB1_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @narrow(ptr %d, ptr %s, i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %acc = phi i32 [ %add, %body ], [ 0, %entry ]
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %pd = phi ptr [ %nd, %body ], [ %d, %entry ]
  %ps = phi ptr [ %ns, %body ], [ %s, %entry ]
  %h = load i16, ptr %ps
  %x = sext i16 %h to i32
  %add = add i32 %acc, %x
  %b = trunc i32 %add to i8
  store i8 %b, ptr %pd
  %nd = getelementptr inbounds i8, ptr %pd, i32 2
  %ns = getelementptr inbounds i8, ptr %ps, i32 -2
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  %r = phi i32 [ 0, %entry ], [ %add, %body ]
  ret i32 %r
}

; A stride of 128 bytes is out of range for a word: a separate ADD.
; CHECK-LABEL: _far:
; CHECK:       CMP{{[[:space:]]+}}D0Ar2, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB2_1
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D0Ar2, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}TXRPT, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT: .LBB2_3:
; CHECK:       GETD{{[[:space:]]+}}D1Re0, [D1Ar1]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D1Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Ar1, D1Ar1, #128
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB2_3
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT: .LBB2_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @far(ptr %s, i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %acc = phi i32 [ %add, %body ], [ 0, %entry ]
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %ps = phi ptr [ %ns, %body ], [ %s, %entry ]
  %v = load i32, ptr %ps
  %add = add i32 %acc, %v
  %ns = getelementptr inbounds i8, ptr %ps, i32 128
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  %r = phi i32 [ 0, %entry ], [ %add, %body ]
  ret i32 %r
}
