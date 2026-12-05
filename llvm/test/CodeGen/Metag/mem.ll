; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Loads and stores of 32, 16 and 8 bits with base plus offset, and global addresses.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

@g = global i32 7
@arr = global [8 x i32] zeroinitializer

; CHECK-LABEL: _load:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @load(ptr %p) {
  %v = load i32, ptr %p
  ret i32 %v
}
; CHECK-LABEL: _loadoff:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0+#12]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @loadoff(ptr %p) {
  %q = getelementptr i32, ptr %p, i32 3
  %v = load i32, ptr %q
  ret i32 %v
}
; CHECK-LABEL: _store:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Re0+#-8], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @store(ptr %p, i32 %v) {
  %q = getelementptr i32, ptr %p, i32 -2
  store i32 %v, ptr %q
  ret void
}
; CHECK-LABEL: _loadfar:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #4000
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @loadfar(ptr %p) {
  %q = getelementptr i32, ptr %p, i32 1000
  %v = load i32, ptr %q
  ret i32 %v
}
; CHECK-LABEL: _bytes:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  GETB{{[[:space:]]+}}D0Ar2, [D0Re0]
; CHECK-NEXT:  GETB{{[[:space:]]+}}D0Re0, [D0Re0+#1]
; CHECK-NEXT:  XSDB{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @bytes(ptr %p) {
  %a = load i8, ptr %p
  %q = getelementptr i8, ptr %p, i32 1
  %b = load i8, ptr %q
  %za = zext i8 %a to i32
  %sb = sext i8 %b to i32
  %r = add i32 %za, %sb
  ret i32 %r
}
; CHECK-LABEL: _halves:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  SETB{{[[:space:]]+}}[D0Re0+#2], D0Ar2
; CHECK-NEXT:  SETW{{[[:space:]]+}}[D0Re0], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @halves(ptr %p, i32 %v) {
  %t = trunc i32 %v to i16
  store i16 %t, ptr %p
  %q = getelementptr i8, ptr %p, i32 2
  %b = trunc i32 %v to i8
  store i8 %b, ptr %q
  ret void
}
; CHECK-LABEL: _global:
; CHECK:       MOVT{{[[:space:]]+}}D0Re0, #HI(_g)
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #LO(_g)
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @global() {
  %v = load i32, ptr @g
  ret i32 %v
}
; CHECK-LABEL: _addr:
; CHECK:       MOVT{{[[:space:]]+}}D0Re0, #HI(_arr)
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #LO(_arr)
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define ptr @addr() {
  ret ptr getelementptr ([8 x i32], ptr @arr, i32 0, i32 2)
}
