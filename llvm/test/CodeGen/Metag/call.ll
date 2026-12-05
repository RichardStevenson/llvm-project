; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Calls: arguments alternate D1Ar1, D0Ar2, D1Ar3, D0Ar4, D1Ar5, D0Ar6, then the stack below A0StP; D1RtP is saved around calls.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare i32 @ext(i32, i32)
declare i32 @ext8(i32, i32, i32, i32, i32, i32, i32, i32)
declare i64 @ext64(i64, i32)

; CHECK-LABEL: _direct:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0.5
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.5, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #5
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, D0.5
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0.5, [A0StP+#-4]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @direct(i32 %a) {
  %r = call i32 @ext(i32 %a, i32 5)
  %s = add i32 %r, %a
  ret i32 %s
}
; CHECK-LABEL: _indirect:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1RtP, D0Re0
; CHECK-NEXT:  SWAP{{[[:space:]]+}}PC, D1RtP
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @indirect(ptr %f, i32 %a) {
  %r = call i32 %f(i32 %a)
  ret i32 %r
}
; CHECK-LABEL: _stackargs:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Ar2
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #3
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, #5
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, D0Ar4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar5, D0Ar6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, #6
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext8
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-16]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @stackargs(i32 %a) {
  %r = call i32 @ext8(i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 %a, i32 8)
  ret i32 %r
}
; CHECK-LABEL: _incoming:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [A0StP+#-8]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [A0StP+#-4]
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @incoming(i32 %a, i32 %b, i32 %c, i32 %d, i32 %e, i32 %f, i32 %g, i32 %h) {
  %r = add i32 %g, %h
  ret i32 %r
}
; CHECK-LABEL: _wide:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext64
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @wide(i64 %a, i32 %b) {
  %r = call i64 @ext64(i64 %a, i32 %b)
  ret i64 %r
}
; CHECK-LABEL: _add64:
; CHECK:       MOV{{[[:space:]]+}}D0Ar6, D1Ar3
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0FrT, D1Ar1
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Ar2, D0Ar4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #1
; CHECK-NEXT:  CMP{{[[:space:]]+}}D0Re0, D0Ar2
; CHECK-NEXT:  BLO{{[[:space:]]+}}.LBB5_2
; CHECK:       MOV{{[[:space:]]+}}D0Ar4, #0
; CHECK-NEXT: .LBB5_2:
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Ar2, D0FrT, D0Ar6
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Ar2, D0Ar2, D0Ar4
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @add64(i64 %a, i64 %b) {
  %r = add i64 %a, %b
  ret i64 %r
}
