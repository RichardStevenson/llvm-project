; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; 32-bit constants: MOV for 16-bit values, MOVT for the high half, ADD for the low half.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

; CHECK-LABEL: _small:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #1234
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @small() {
  ret i32 1234
}
; CHECK-LABEL: _negative:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #-5
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @negative() {
  ret i32 -5
}
; CHECK-LABEL: _u16:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #65535
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @u16() {
  ret i32 65535
}
; CHECK-LABEL: _hionly:
; CHECK:       MOVT{{[[:space:]]+}}D0Re0, #4660
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @hionly() {
  ret i32 305397760
}
; CHECK-LABEL: _full:
; CHECK:       MOVT{{[[:space:]]+}}D0Re0, #4660
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0Re0, #22136
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @full() {
  ret i32 305419896
}
