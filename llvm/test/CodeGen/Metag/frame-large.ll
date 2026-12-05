; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Frames of 64K and more: the frame size and offsets beyond 16 bits are added
; and subtracted in two steps, ADD/SUB for the low half and ADDT/SUBT for the
; high half (80000 = 65536 + 14464).
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare void @use(ptr)

; CHECK-LABEL: _huge:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #14464
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D1Ar1, D1Ar1, #14464
; CHECK-NEXT:  SUBT{{[[:space:]]+}}D1Ar1, D1Ar1, #1
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0StP+#-4]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #14464
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @huge() {
  %x = alloca [20000 x i32]
  call void @use(ptr %x)
  %q = getelementptr [20000 x i32], ptr %x, i32 0, i32 19999
  %v = load i32, ptr %q
  ret i32 %v
}

; An access 80000 bytes down: the address is formed in A0.2.
; CHECK-LABEL: _hugefar:
; CHECK:       CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  MOV{{[[:space:]]+}}A0.2, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0.2, A0.2, #14464
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0.2, A0.2, #1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0.2]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #14464
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0StP, A0StP, #1
define i32 @hugefar() {
  %x = alloca [20000 x i32]
  call void @use(ptr %x)
  %v = load i32, ptr %x
  ret i32 %v
}

; Two pairs: still popped one by one (4 instructions against 6 for MGETL).
; CHECK-LABEL: _hugekeep:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #14464
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK:       ADD{{[[:space:]]+}}D0Re0, D1.5, D0.5
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #14464
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
define i32 @hugekeep(i32 %a, i32 %b) {
  %x = alloca [20000 x i32]
  call void @use(ptr %x)
  %r = add i32 %a, %b
  ret i32 %r
}

; With a frame pointer (80016 = 65536 + 14480; the last element is at
; A0FrP + 80004 = A0FrP + 65536 + 14468).
; CHECK-LABEL: _hugevla:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #14480
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], A0FrP
; CHECK-NEXT:  MOV{{[[:space:]]+}}A0FrP, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0FrP, A0FrP, #14480
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0FrP, A0FrP, #1
; CHECK:       MOV{{[[:space:]]+}}A0.2, A0FrP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0.2, A0.2, #14468
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0.2, A0.2, #1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0.2]
; CHECK:       MOV{{[[:space:]]+}}A0StP, A0FrP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #14480
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  GETD{{[[:space:]]+}}A0FrP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #14480
; CHECK-NEXT:  SUBT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @hugevla(i32 %n) {
  %x = alloca [20000 x i32]
  %v = alloca i32, i32 %n
  call void @use(ptr %x)
  call void @use(ptr %v)
  %q = getelementptr [20000 x i32], ptr %x, i32 0, i32 19999
  %r = load i32, ptr %q
  ret i32 %r
}

; Exactly 64K above the pairs: the low half is zero, ADDT alone.
; CHECK-LABEL: _even:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADDT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK:       SUBT{{[[:space:]]+}}A0StP, A0StP, #1
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
define void @even() {
  %x = alloca [16384 x i32]
  call void @use(ptr %x)
  ret void
}
