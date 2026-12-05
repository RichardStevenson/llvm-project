; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Loads from base + index register, [Rb+Ri]: base and index in one unit
; (D0 here), the result in either.  A constant offset keeps [Rb+#imm].
;
; RUN: llc -mtriple=metag -O2 < %s | FileCheck %s

; A table lookup (the CRC kernel's inner step).
; CHECK-LABEL: _word:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Ar2, D0Ar2, #2
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [D0Re0+D0Ar2]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @word(ptr %t, i32 %i) {
  %a = getelementptr i32, ptr %t, i32 %i
  %v = load i32, ptr %a
  ret i32 %v
}

; CHECK-LABEL: _half:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  GETW{{[[:space:]]+}}D0Re0, [D0Re0+D0Ar2]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @half(ptr %t, i32 %i) {
  %a = getelementptr i8, ptr %t, i32 %i
  %v = load i16, ptr %a
  %x = zext i16 %v to i32
  ret i32 %x
}

; CHECK-LABEL: _sbyte:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  GETB{{[[:space:]]+}}D0Re0, [D0Re0+D0Ar2]
; CHECK-NEXT:  XSDB{{[[:space:]]+}}D0Re0, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @sbyte(ptr %t, i32 %i) {
  %a = getelementptr i8, ptr %t, i32 %i
  %v = load i8, ptr %a
  %x = sext i8 %v to i32
  ret i32 %x
}

; CHECK-LABEL: _const:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [D1Ar1+#12]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @const(ptr %t) {
  %a = getelementptr i32, ptr %t, i32 3
  %v = load i32, ptr %a
  ret i32 %v
}
