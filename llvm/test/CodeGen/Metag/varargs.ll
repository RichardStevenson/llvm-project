; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Variadic functions: the unnamed register slots are stored above the stack arguments so the list is one descending run; va_start gives the address one word above the first unnamed slot; va_arg steps down, to a multiple of eight for a value of two words.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare void @llvm.va_start(ptr)
declare void @llvm.va_end(ptr)
declare i32 @vext(i32, ...)
declare void @take(ptr)

; CHECK-LABEL: _first:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, D1Ar3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0FrT
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-20], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-24], D0Ar6
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @first(i32 %n, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  %cur = load ptr, ptr %ap
  %nxt = getelementptr i8, ptr %cur, i32 -4
  store ptr %nxt, ptr %ap
  %v = load i32, ptr %nxt
  call void @llvm.va_end(ptr %ap)
  ret i32 %v
}
; CHECK-LABEL: _after_wide:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar5
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar6
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #12
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @after_wide(i32 %n, i64 %w, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  call void @take(ptr %ap)
  ret void
}
; CHECK-LABEL: _all_named_in_registers:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #12
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @all_named_in_registers(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  call void @take(ptr %ap)
  ret void
}
; CHECK-LABEL: _named_on_stack:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #16
; CHECK-NEXT:  OR{{[[:space:]]+}}D0Re0, D0Re0, #4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _take
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @named_on_stack(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, i32 %g, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  call void @take(ptr %ap)
  ret void
}
; CHECK-LABEL: _pass:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, #3
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, #5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, D0Ar6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar5, D0FrT
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, #6
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _vext
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @pass(i32 %x) {
  %r = call i32 (i32, ...) @vext(i32 1, i32 %x, i64 12884901890, i32 5, i32 6)
  ret i32 %r
}
; CHECK-LABEL: _vaarg_inst:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, D1Ar3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0FrT
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-20], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-24], D0Ar6
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, #8
; CHECK-NEXT:  AND{{[[:space:]]+}}D0Re0, D0Re0, #-8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @vaarg_inst(i32 %n, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  %v = va_arg ptr %ap, i32
  %w = va_arg ptr %ap, i64
  %t = trunc i64 %w to i32
  %r = add i32 %v, %t
  ret i32 %r
}
; CHECK-LABEL: _vaarg_fp:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, D1Ar3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0FrT
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-20], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-24], D0Ar6
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, #8
; CHECK-NEXT:  AND{{[[:space:]]+}}D0Re0, D0Re0, #-8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [D0Re0+#4]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D0Ar2
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define double @vaarg_fp(i32 %n, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  %f = va_arg ptr %ap, float
  %d = va_arg ptr %ap, double
  ret double %d
}
; CHECK-LABEL: _vaarg_small:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, D1Ar3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Ar4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-20], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-24], D0Ar6
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, #4
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0FrT
; CHECK-NEXT:  AND{{[[:space:]]+}}D0Re0, D0Ar2, #255
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [D0FrT]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #24
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @vaarg_small(i32 %n, ...) {
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  %c = va_arg ptr %ap, i8
  %p = va_arg ptr %ap, ptr
  %v = load i32, ptr %p
  %e = zext i8 %c to i32
  %r = add i32 %v, %e
  ret i32 %r
}
