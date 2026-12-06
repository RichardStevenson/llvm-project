; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; The late rewrites: flags from the operation itself (TST, ANDS, SUBS), a conditional MOV, ADD or SUB in place of a branch around one instruction, and values made in the D1 register that wants them.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare i32 @ext3(i32, i32, i32)
declare void @sink(i32)
@words = external global [8 x i32]

; An AND made only to be tested is a TST, and the choice between two
; constants is a conditional SUB.
; CHECK-LABEL: _test_bit:
; CHECK:       TST{{[[:space:]]+}}D1Ar1, #16
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #3
; CHECK-NEXT:  ADDEQ{{[[:space:]]+}}D0Re0, D0Re0, #4
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @test_bit(i32 %x) {
  %a = and i32 %x, 16
  %c = icmp ne i32 %a, 0
  %r = select i1 %c, i32 3, i32 7
  ret i32 %r
}

; The AND result is also wanted: ANDS.
; CHECK-LABEL: _and_kept:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5
; CHECK-NEXT:  ANDS{{[[:space:]]+}}D0.5, D1Ar1, D0Ar2
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB1_1
; CHECK:       MOV{{[[:space:]]+}}D1Ar1, D0.5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _sink
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0.5
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB1_2
; CHECK-NEXT: .LBB1_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #9
; CHECK-NEXT: .LBB1_2:
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @and_kept(i32 %x, i32 %y) {
  %a = and i32 %x, %y
  %c = icmp eq i32 %a, 0
  br i1 %c, label %zero, label %other
zero:
  ret i32 9
other:
  call void @sink(i32 %a)
  ret i32 %a
}

; A subtraction whose result is tested for zero: SUBS.
; CHECK-LABEL: _sub_zero:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5
; CHECK-NEXT:  SUBS{{[[:space:]]+}}D0.5, D1Ar1, #100
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB2_1
; CHECK:       MOV{{[[:space:]]+}}D1Ar1, D0.5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _sink
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0.5
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB2_2
; CHECK-NEXT: .LBB2_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #9
; CHECK-NEXT: .LBB2_2:
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sub_zero(i32 %x) {
  %d = sub i32 %x, 100
  %c = icmp eq i32 %d, 0
  br i1 %c, label %zero, label %other
zero:
  ret i32 9
other:
  call void @sink(i32 %d)
  ret i32 %d
}

; A signed test of the result keeps the CMP: the flag-setting forms answer
; only "zero or not" the way a comparison with zero does.
; CHECK-LABEL: _sub_sign:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0.5, D1Ar1, #100
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0.5, #-1
; CHECK-NEXT:  BLE{{[[:space:]]+}}.LBB3_1
; CHECK:       MOV{{[[:space:]]+}}D1Ar1, D0.5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _sink
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0.5
; CHECK-NEXT:  B{{[[:space:]]+}}.LBB3_2
; CHECK-NEXT: .LBB3_1:
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #9
; CHECK-NEXT: .LBB3_2:
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sub_sign(i32 %x) {
  %d = sub i32 %x, 100
  %c = icmp slt i32 %d, 0
  br i1 %c, label %neg, label %other
neg:
  ret i32 9
other:
  call void @sink(i32 %d)
  ret i32 %d
}

; A truth value: 1, then a conditional SUB.
; CHECK-LABEL: _truth:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  SUBGE{{[[:space:]]+}}D0Re0, D0Re0, #1
; CHECK:       MOV{{[[:space:]]+}}PC, D1RtP
define i32 @truth(i32 %x, i32 %y) {
  %c = icmp slt i32 %x, %y
  %r = zext i1 %c to i32
  ret i32 %r
}

; A choice between two registers: a conditional MOV.
; CHECK-LABEL: _choose:
; CHECK:       CMP{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  MOVLE{{[[:space:]]+}}D1Ar3, D0Ar2
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @choose(i32 %x, i32 %y, i32 %z) {
  %c = icmp sgt i32 %x, %y
  %r = select i1 %c, i32 %z, i32 %y
  ret i32 %r
}

; Constants too far apart for a conditional ADD keep the branch.
; CHECK-LABEL: _far_apart:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #1000
; CHECK-NEXT:  CMP{{[[:space:]]+}}D1Ar1, #4
; CHECK-NEXT:  BEQ{{[[:space:]]+}}.LBB6_2
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #7
; CHECK-NEXT: .LBB6_2:
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @far_apart(i32 %x) {
  %c = icmp eq i32 %x, 4
  %r = select i1 %c, i32 1000, i32 7
  ret i32 %r
}

; Arguments for the D1 registers are made there: a constant, a 32-bit
; constant, a load, an address.
; CHECK-LABEL: _d1_args:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Ar3, [D1Ar1+#8]
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Ar1, #4660
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Ar1, D1Ar1, #22136
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext3
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, D0Re0
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Ar3, #HI(_words)
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Ar3, D1Ar3, #LO(_words)
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, #7
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext3
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @d1_args(ptr %p) {
  %q = getelementptr i32, ptr %p, i32 2
  %v = load i32, ptr %q
  %r = call i32 @ext3(i32 305419896, i32 5, i32 %v)
  %s = call i32 @ext3(i32 7, i32 %r, i32 ptrtoint (ptr @words to i32))
  ret i32 %s
}

; The address of a local as the first argument.
; CHECK-LABEL: _d1_local:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  SUB{{[[:space:]]+}}D1Ar1, A0StP, #16
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, #2
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext3
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @d1_local() {
  %x = alloca [4 x i32]
  %a = ptrtoint ptr %x to i32
  %r = call i32 @ext3(i32 %a, i32 1, i32 2)
  ret i32 %r
}

; A constant wanted in two registers is loaded into each.
; CHECK-LABEL: _d1_twice:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, #0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext3
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @d1_twice() {
  %r = call i32 @ext3(i32 0, i32 0, i32 0)
  ret i32 %r
}

; Fields of one object share the register that holds its address.
; CHECK-LABEL: _fields:
; CHECK:       MOVT{{[[:space:]]+}}D1Re0, #HI(_words)
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Re0, D1Re0, #LO(_words)
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D1Re0+#4]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [D1Re0+#12]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Re0+#20], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @fields() {
  %a = load i32, ptr getelementptr ([8 x i32], ptr @words, i32 0, i32 1)
  %b = load i32, ptr getelementptr ([8 x i32], ptr @words, i32 0, i32 3)
  %s = add i32 %a, %b
  store i32 %s, ptr getelementptr ([8 x i32], ptr @words, i32 0, i32 5)
  ret i32 %s
}

; Results in D1: a sum and a shift by a register wanted as arguments are
; made in D1Ar1 and D1Ar3 (these forms take a result in any unit); the
; shift's sources and the sign extension stay in D0.
declare void @take3(i32, i32, i32)
; CHECK-LABEL: _args_d1:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  ADD{{[[:space:]]+}}D1Ar1, D1Ar1, D0Ar2
; CHECK-NEXT:  LSL{{[[:space:]]+}}D1Ar3, D0Ar2, D0Re0
; CHECK-NEXT:  XSDB{{[[:space:]]+}}D0Ar2, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take3
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @args_d1(i32 %a, i32 %b, i32 %c) {
  %s = add i32 %a, %b
  %t = shl i32 %b, %c
  %u = trunc i32 %c to i8
  %v = sext i8 %u to i32
  call void @take3(i32 %s, i32 %v, i32 %t)
  ret void
}
