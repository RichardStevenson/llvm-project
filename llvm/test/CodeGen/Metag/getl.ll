; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; A 64-bit load or store of an 8-byte aligned word is one GETL or SETL
; through a D0/D1 pair; a less aligned one stays two words.
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; CHECK-LABEL: _copy:
; CHECK: GETL D0Re0, D1Re0, [D0Ar2]
; CHECK-NEXT: SETL [D1Ar1], D0Re0, D1Re0
define void @copy(ptr %p, ptr %q) {
  %v = load i64, ptr %q, align 8
  store i64 %v, ptr %p, align 8
  ret void
}

; CHECK-LABEL: _dcopy:
; CHECK: GETL D0Re0, D1Re0, [D0Ar2+#248]
; CHECK-NEXT: SETL [D1Ar1+#-256], D0Re0, D1Re0
define void @dcopy(ptr %p, ptr %q) {
  %qa = getelementptr i8, ptr %q, i32 248
  %pa = getelementptr i8, ptr %p, i32 -256
  %v = load double, ptr %qa, align 8
  store double %v, ptr %pa, align 8
  ret void
}

; Out of the 6-bit range (scaled by 8): the address is computed first.
; CHECK-LABEL: _far:
; CHECK: ADD [[R:D[01][A-Za-z0-9.]+]], D1Ar1, #256
; CHECK: GETL D0Re0, D1Re0, {{\[}}[[R]]{{\]}}
define i64 @far(ptr %q) {
  %qa = getelementptr i8, ptr %q, i32 256
  %v = load i64, ptr %qa, align 8
  ret i64 %v
}

; CHECK-LABEL: _unaligned:
; CHECK-NOT: GETL
; CHECK-NOT: SETL
; CHECK: GETD
; CHECK: GETD
; CHECK: MOV PC, D1RtP
define void @unaligned(ptr %p, ptr %q) {
  %v = load i64, ptr %q, align 4
  store i64 %v, ptr %p, align 4
  ret void
}

; A stack slot: 12-bit offset from the stack pointer, scaled by 8.
; CHECK-LABEL: _slot:
; CHECK: SETL [A0StP+#-8], D0Ar2, D1Ar1
; CHECK: GETL D0Re0, D1Re0, [A0StP+#-8]
define i64 @slot(i64 %x) {
  %s = alloca i64, align 8
  store volatile i64 %x, ptr %s, align 8
  %v = load volatile i64, ptr %s, align 8
  ret i64 %v
}

; A pair kept across calls in a loop: its copies from the result registers
; stay, because the SETL after the loop reads both halves.
@y = global i64 0, align 8
declare i64 @f(i64, i64)
declare i32 @g(i64)
; CHECK-LABEL: _keep:
; CHECK: GETL [[L:D0\.[5-7]]], [[H:D1\.[5-7]]], [D0Re0]
; CHECK: CALLR D1RtP, _f
; CHECK-NEXT: MOV [[L]], D0Re0
; CHECK-NEXT: MOV [[H]], D1Re0
; CHECK: CALLR D1RtP, _g
; CHECK: SETL [D0Re0], [[L]], [[H]]
define void @keep(i64 %k) {
entry:
  %y0 = load i64, ptr @y, align 8
  br label %loop
loop:
  %v = phi i64 [ %y0, %entry ], [ %s, %loop ]
  %s = call i64 @f(i64 %v, i64 %k)
  %c = call i32 @g(i64 %s)
  %t = icmp sgt i32 %c, 0
  br i1 %t, label %loop, label %exit
exit:
  store i64 %s, ptr @y, align 8
  ret void
}
