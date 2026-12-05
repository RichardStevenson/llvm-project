; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; The return address is what D1RtP held on entry and the frame address the stack pointer on entry; an outer frame has neither.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare ptr @llvm.returnaddress(i32)
declare ptr @llvm.frameaddress(i32)
declare void @callee()

; CHECK-LABEL: _ret_addr:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define ptr @ret_addr() {
  %r = call ptr @llvm.returnaddress(i32 0)
  ret ptr %r
}

; CHECK-LABEL: _ret_addr_after_call:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-4], D0.5
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.5, D1RtP
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _callee
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, D0.5
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0.5, [A0StP+#-4]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define ptr @ret_addr_after_call() {
  call void @callee()
  %r = call ptr @llvm.returnaddress(i32 0)
  ret ptr %r
}

; CHECK-LABEL: _ret_addr_outer:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define ptr @ret_addr_outer() {
  %r = call ptr @llvm.returnaddress(i32 1)
  ret ptr %r
}

; CHECK-LABEL: _frame_addr:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define ptr @frame_addr() {
  %r = call ptr @llvm.frameaddress(i32 0)
  ret ptr %r
}
