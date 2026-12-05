; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; A function with an allocation of run-time size keeps the entry value of the stack pointer in A0FrP, saves the caller's A0FrP in its frame, and makes room for stack arguments call by call. The stack grows up: a block is the space from the old stack pointer to the new one.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare void @use(ptr)
declare i32 @ext8(i32, i32, i32, i32, i32, i32, i32, i32)

; The stack pointer rises before anything is stored, the size is rounded to 8, and the block is not handed out until the stack pointer has moved past it.
define i32 @vla(i32 %n) {
; CHECK-LABEL: _vla:
; CHECK:       ADD A0StP, A0StP, #16
; CHECK-NEXT:  SETD [A0StP+#-8], A0FrP
; CHECK-NEXT:  MOV A0FrP, A0StP
; CHECK-NEXT:  SUB A0FrP, A0FrP, #16
; CHECK-NEXT:  SETD [A0FrP+#4], D0.5
; CHECK-NEXT:  SETD [A0FrP], D1RtP
; CHECK:       LSL D0Re0, D0Re0, #2
; CHECK-NEXT:  ADD D0Re0, D0Re0, #7
; CHECK-NEXT:  AND D0Re0, D0Re0, #-8
; CHECK-NEXT:  MOV D0.5, A0StP
; CHECK-NEXT:  ADD D0Re0, D0.5, D0Re0
; CHECK-NEXT:  MOV A0StP, D0Re0
; CHECK-NEXT:  MOV D1Ar1, D0.5
; CHECK-NEXT:  CALLR D1RtP, _use
; CHECK-NEXT:  GETD D0Re0, [D0.5]
; CHECK-NEXT:  GETD D1RtP, [A0FrP]
; CHECK-NEXT:  GETD D0.5, [A0FrP+#4]
; CHECK-NEXT:  MOV A0StP, A0FrP
; CHECK-NEXT:  ADD A0StP, A0StP, #16
; CHECK-NEXT:  GETD A0FrP, [A0StP+#-8]
; CHECK-NEXT:  SUB A0StP, A0StP, #16
; CHECK-NEXT:  MOV PC, D1RtP
  %a = alloca i32, i32 %n
  call void @use(ptr %a)
  %v = load i32, ptr %a
  ret i32 %v
}

; More alignment than the stack has: the block starts at the next boundary.
define void @over(i32 %n) {
; CHECK-LABEL: _over:
; CHECK:       ADD D0Re0, D0Re0, #7
; CHECK-NEXT:  AND D0Re0, D0Re0, #-8
; CHECK-NEXT:  MOV D0Ar2, A0StP
; CHECK-NEXT:  ADD D0Ar2, D0Ar2, #31
; CHECK-NEXT:  AND D0Ar2, D0Ar2, #-32
; CHECK-NEXT:  ADD D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  MOV A0StP, D0Re0
; CHECK-NEXT:  MOV D1Ar1, D0Ar2
; CHECK-NEXT:  CALLR D1RtP, _use
  %a = alloca i8, i32 %n, align 32
  call void @use(ptr %a)
  ret void
}

; Incoming stack arguments lie below A0FrP. A call with stack arguments raises the stack pointer for them, stores them as the topmost words and lowers it again.
define i32 @stackargs(i32 %n, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, i32 %g, i32 %h) {
; CHECK-LABEL: _stackargs:
; CHECK:       CALLR D1RtP, _use
; CHECK-NEXT:  ADD A0StP, A0StP, #8
; CHECK-NEXT:  GETD D0Re0, [A0FrP+#-8]
; CHECK-NEXT:  SETD [A0StP+#-8], D0Re0
; CHECK-NEXT:  GETD D0Re0, [A0FrP+#-4]
; CHECK-NEXT:  SETD [A0StP+#-4], D0Re0
; CHECK:       CALLR D1RtP, _ext8
; CHECK-NEXT:  SUB A0StP, A0StP, #8
  %a = alloca i8, i32 %n
  call void @use(ptr %a)
  %r = call i32 @ext8(i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 %g, i32 %h)
  ret i32 %r
}

; No allocation of run-time size: no frame pointer.
define void @fixed() {
; CHECK-LABEL: _fixed:
; CHECK-NOT:   A0FrP
; CHECK:       MOV PC, D1RtP
  %x = alloca i32
  call void @use(ptr %x)
  ret void
}
