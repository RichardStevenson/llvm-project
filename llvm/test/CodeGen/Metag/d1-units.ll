; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Values in both data units.  The late pass that moves results into D1 is
; off here, so what is checked is what selection and allocation do.
;
; RUN: llc -mtriple=metag -verify-machineinstrs -metag-peephole-retarget=0 < %s | FileCheck %s

; An argument that arrives in D1Ar1 is used where it is, as a base address.
; CHECK-LABEL: _store_arg:
; CHECK:       SETD{{[[:space:]]+}}[D1Ar1], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @store_arg(ptr %p, i32 %v) {
  store i32 %v, ptr %p
  ret void
}

; A stored argument from D1Ar3, at a base in D1Ar1.
; CHECK-LABEL: _store_d1:
; CHECK:       SETD{{[[:space:]]+}}[D1Ar1+#8], D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @store_d1(ptr %p, i32 %a, i32 %v) {
  %q = getelementptr i32, ptr %p, i32 2
  store i32 %v, ptr %q
  ret void
}

declare void @take(i32, i32)

; Constants for arguments are made in their argument registers.
; CHECK-LABEL: _const_args:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  MOVT{{[[:space:]]+}}D1Ar1, #4660
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #7
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @const_args() {
  call void @take(i32 305397760, i32 7)
  ret void
}

; Twelve values live at once fit in the two units without a spill: no frame.
; CHECK-LABEL: _twelve:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0.5, D0.6
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D1Ar1]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Re0, [D1Ar1+#4]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [D1Ar1+#8]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar4, [D1Ar1+#12]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Ar3, [D1Ar1+#16]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar6, [D1Ar1+#20]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1Ar5, [D1Ar1+#24]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0FrT, [D1Ar1+#28]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0.5, [D1Ar1+#32]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1.5, [D1Ar1+#36]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0.6, [D1Ar1+#40]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1.6, [D1Ar1+#44]
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#44], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D1Re0, #2
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#40], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, #3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#36], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar4, #4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#32], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D1Ar3, #5
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#28], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar6, #6
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#24], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D1Ar5, #7
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#20], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0FrT, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#16], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0.5, #9
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#12], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D1.5, #10
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#8], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0.6, #11
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1+#4], D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D1.6, #12
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D1Ar1], D0Re0
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.6, D1.6, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @twelve(ptr %p) {
  %a0 = getelementptr i32, ptr %p, i32 0
  %v0 = load volatile i32, ptr %a0
  %a1 = getelementptr i32, ptr %p, i32 1
  %v1 = load volatile i32, ptr %a1
  %a2 = getelementptr i32, ptr %p, i32 2
  %v2 = load volatile i32, ptr %a2
  %a3 = getelementptr i32, ptr %p, i32 3
  %v3 = load volatile i32, ptr %a3
  %a4 = getelementptr i32, ptr %p, i32 4
  %v4 = load volatile i32, ptr %a4
  %a5 = getelementptr i32, ptr %p, i32 5
  %v5 = load volatile i32, ptr %a5
  %a6 = getelementptr i32, ptr %p, i32 6
  %v6 = load volatile i32, ptr %a6
  %a7 = getelementptr i32, ptr %p, i32 7
  %v7 = load volatile i32, ptr %a7
  %a8 = getelementptr i32, ptr %p, i32 8
  %v8 = load volatile i32, ptr %a8
  %a9 = getelementptr i32, ptr %p, i32 9
  %v9 = load volatile i32, ptr %a9
  %a10 = getelementptr i32, ptr %p, i32 10
  %v10 = load volatile i32, ptr %a10
  %a11 = getelementptr i32, ptr %p, i32 11
  %v11 = load volatile i32, ptr %a11
  %w0 = add i32 %v0, 1
  %w1 = add i32 %v1, 2
  %w2 = add i32 %v2, 3
  %w3 = add i32 %v3, 4
  %w4 = add i32 %v4, 5
  %w5 = add i32 %v5, 6
  %w6 = add i32 %v6, 7
  %w7 = add i32 %v7, 8
  %w8 = add i32 %v8, 9
  %w9 = add i32 %v9, 10
  %w10 = add i32 %v10, 11
  %w11 = add i32 %v11, 12
  store volatile i32 %w0, ptr %a11
  store volatile i32 %w1, ptr %a10
  store volatile i32 %w2, ptr %a9
  store volatile i32 %w3, ptr %a8
  store volatile i32 %w4, ptr %a7
  store volatile i32 %w5, ptr %a6
  store volatile i32 %w6, ptr %a5
  store volatile i32 %w7, ptr %a4
  store volatile i32 %w8, ptr %a3
  store volatile i32 %w9, ptr %a2
  store volatile i32 %w10, ptr %a1
  store volatile i32 %w11, ptr %a0
  ret void
}

; A shift by a register takes both sources from D0: the first argument,
; in D1Ar1, is copied; the result may be in D1.
; CHECK-LABEL: _shl_d1:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @shl_d1(i32 %a, i32 %b) {
  %r = shl i32 %a, %b
  ret i32 %r
}

; A shift by a constant takes any unit.
; CHECK-LABEL: _shli_d1:
; CHECK:       LSL{{[[:space:]]+}}D0Re0, D1Ar1, #3
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @shli_d1(i32 %a) {
  %r = shl i32 %a, 3
  ret i32 %r
}

; Sign extension stays in one unit (D0): (short)x from D1Ar1 is a copy and
; an XSDW in D0.
; CHECK-LABEL: _sext16_d1:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  XSDW{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sext16_d1(i32 %x) {
  %t = trunc i32 %x to i16
  %r = sext i16 %t to i32
  ret i32 %r
}

; Three-register arithmetic with sources in both units.
; CHECK-LABEL: _mixed:
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D1Ar1, D0Ar2
; CHECK-NEXT:  MULD{{[[:space:]]+}}D0Re0, D0Re0, D1Ar3
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @mixed(i32 %a, i32 %b, i32 %c) {
  %s = add i32 %a, %b
  %t = mul i32 %s, %c
  %u = sub i32 %t, %a
  ret i32 %u
}
