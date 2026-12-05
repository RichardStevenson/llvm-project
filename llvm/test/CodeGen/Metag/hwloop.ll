; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; The hardware loop: a counted loop sets TXRPT to the number of turns less
; one and ends with BR, which branches and counts down while TXRPT is not
; zero.  Loops in which anything can become a call keep their compare, and
; so does code built for the smallest size.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; The exit test at the top: "BR 1f" over the branch out of the loop.
; CHECK-LABEL: _top:
; CHECK:       SUB{{[[:space:]]+}}D1Re0, D0Ar2, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D1Re0, D0Ar2
; CHECK-NEXT:  SUBLS{{[[:space:]]+}}D0Ar4, D0Ar4, #1
; CHECK:       CMP{{[[:space:]]+}}D0Ar4, #0
; CHECK-NEXT:  MOVEQ{{[[:space:]]+}}D0Re0, D1Re0
; CHECK:       MOV{{[[:space:]]+}}TXRPT, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  BR{{[[:space:]]+}}1f
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB0_7
; CHECK-NEXT: 1:
; CHECK-NEXT: .LBB0_6:
; CHECK:       SETB{{[[:space:]]+}}[D1Ar1+#1++], D0Re0
; CHECK-NEXT:  BR{{[[:space:]]+}}.LBB0_6
; CHECK-NEXT: .LBB0_7:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @top(ptr %p, ptr %e) {
entry:
  br label %cond

cond:
  %q = phi ptr [ %p, %entry ], [ %next, %body ]
  %more = icmp ult ptr %q, %e
  br i1 %more, label %body, label %end

body:
  store i8 0, ptr %q
  %next = getelementptr inbounds i8, ptr %q, i32 1
  br label %cond

end:
  ret void
}

; A call in the loop: the callee may use TXRPT.
; CHECK-LABEL: _calls:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.5, D1Ar1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0.5, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB1_3
; CHECK-NEXT: .LBB1_1:
; CHECK:       MOV{{[[:space:]]+}}D1Ar1, D0.5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext
; CHECK-NEXT:  SUBS{{[[:space:]]+}}D0.5, D0.5, #1
; CHECK-NEXT:  BNE{{[[:space:]]+}}.LBB1_1
; CHECK-NEXT: .LBB1_3:
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
declare void @ext(i32)
define void @calls(i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  call void @ext(i32 %i)
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  ret void
}

; A division is a call to the library here.
; CHECK-LABEL: _divides:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5, D0.6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.5, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.6, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1.5, #0
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0.6, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB2_3
; CHECK-NEXT: .LBB2_1:
; CHECK:       MOV{{[[:space:]]+}}D1Ar1, D0.6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, D0.5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, ___udivsi3
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1.5, D1.5, D0Re0
; CHECK-NEXT:  SUBS{{[[:space:]]+}}D0.6, D0.6, #1
; CHECK-NEXT:  BNE{{[[:space:]]+}}.LBB2_1
; CHECK-NEXT: .LBB2_3:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1.5
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.6, D1.6, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @divides(i32 %n, i32 %d) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %s = phi i32 [ %add, %body ], [ 0, %entry ]
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %q = udiv i32 %i, %d
  %add = add i32 %s, %q
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  %r = phi i32 [ 0, %entry ], [ %add, %body ]
  ret i32 %r
}

; Smallest size: the compare stays.
; CHECK-LABEL: _small:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT: .LBB3_2:
; CHECK:       CMP{{[[:space:]]+}}D0Ar2, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB3_3
; CHECK:       GETD{{[[:space:]]+}}D1Re0, [D1Ar1+#4++]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D1Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Ar2, D0Ar2, #1
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB3_2
; CHECK-NEXT: .LBB3_3:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @small(ptr %p, i32 %n) minsize {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %s = phi i32 [ %add, %body ], [ 0, %entry ]
  %i = phi i32 [ %inc, %body ], [ 0, %entry ]
  %a = getelementptr inbounds i32, ptr %p, i32 %i
  %v = load i32, ptr %a
  %add = add i32 %s, %v
  %inc = add i32 %i, 1
  %done = icmp eq i32 %inc, %n
  br i1 %done, label %end, label %body

end:
  %r = phi i32 [ 0, %entry ], [ %add, %body ]
  ret i32 %r
}

; Intrinsics that become instructions (here a clamp and a rotate) do not
; stop the hardware loop.
; CHECK-LABEL: _clamp:
; CHECK:       CMP{{[[:space:]]+}}D0Ar2, #0
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB4_1
; CHECK:       SUB{{[[:space:]]+}}D0Re0, D0Ar2, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}TXRPT, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB4_3
; CHECK-NEXT: .LBB4_7:
; CHECK:       LSR{{[[:space:]]+}}D0Ar2, D0Re0, #25
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, #7
; CHECK-NEXT:  OR{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D1Re0
; CHECK-NEXT:  BR{{[[:space:]]+}}1f
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB4_8
; CHECK-NEXT: 1:
; CHECK-NEXT: .LBB4_3:
; CHECK:       GETD{{[[:space:]]+}}D1Re0, [D1Ar1+#4++]
; CHECK-NEXT:  CMP{{[[:space:]]+}}D1Re0, #32767
; CHECK-NEXT:  BLT{{[[:space:]]+}}.LBB4_5
; CHECK:       MOV{{[[:space:]]+}}D1Re0, #32767
; CHECK-NEXT: .LBB4_5:
; CHECK:       CMP{{[[:space:]]+}}D1Re0, #-32768
; CHECK-NEXT:  BGT{{[[:space:]]+}}.LBB4_7
; CHECK:       MOV{{[[:space:]]+}}D1Re0, #-32768
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB4_7
; CHECK-NEXT: .LBB4_8:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT: .LBB4_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
declare i32 @llvm.smin.i32(i32, i32)
declare i32 @llvm.smax.i32(i32, i32)
declare i32 @llvm.fshl.i32(i32, i32, i32)
define i32 @clamp(ptr %p, i32 %n) {
entry:
  %z = icmp eq i32 %n, 0
  br i1 %z, label %end, label %body

body:
  %acc = phi i32 [ %add, %body ], [ 0, %entry ]
  %i = phi i32 [ %dec, %body ], [ %n, %entry ]
  %q = phi ptr [ %nq, %body ], [ %p, %entry ]
  %v = load i32, ptr %q
  %lo = call i32 @llvm.smin.i32(i32 %v, i32 32767)
  %c = call i32 @llvm.smax.i32(i32 %lo, i32 -32768)
  %r = call i32 @llvm.fshl.i32(i32 %acc, i32 %acc, i32 7)
  %add = add i32 %r, %c
  %nq = getelementptr inbounds i8, ptr %q, i32 4
  %dec = add i32 %i, -1
  %done = icmp eq i32 %dec, 0
  br i1 %done, label %end, label %body

end:
  %res = phi i32 [ 0, %entry ], [ %add, %body ]
  ret i32 %res
}
