; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Frames on the upward-growing stack: locals at negative offsets from A0StP, large offsets through A0.2.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare void @use(ptr)

; CHECK-LABEL: _local:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #3
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Re0
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @local() {
  %x = alloca i32
  store i32 3, ptr %x
  call void @use(ptr %x)
  %v = load i32, ptr %x
  ret i32 %v
}
; CHECK-LABEL: _big:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #12000
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, #12000
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0StP+#-4]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #12000
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @big() {
  %x = alloca [3000 x i32]
  call void @use(ptr %x)
  %q = getelementptr [3000 x i32], ptr %x, i32 0, i32 2999
  %v = load i32, ptr %q
  ret i32 %v
}
; CHECK-LABEL: _far:
; CHECK:       SETL{{[[:space:]]+}}[A0StP++], D0FrT, D1RtP
; CHECK-NEXT:  ADD{{[[:space:]]+}}A0StP, A0StP, #12000
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Re0, #12000
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  MOV{{[[:space:]]+}}A0.2, A0StP
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0.2, A0.2, #12000
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0.2]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #12000
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @far() {
  %x = alloca [3000 x i32]
  call void @use(ptr %x)
  %v = load i32, ptr %x
  ret i32 %v
}
; CHECK-LABEL: _keep:
; CHECK:       MSETL{{[[:space:]]+}}[A0StP++], D0FrT, D0.5, D0.6
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.5, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0.6, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _use
; CHECK-NEXT:  ADD{{[[:space:]]+}}D0Re0, D0.6, D0.5
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.6, D1.6, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0.5, D1.5, [--A0StP]
; CHECK-NEXT:  GETL{{[[:space:]]+}}D0FrT, D1RtP, [--A0StP]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @keep(i32 %a, i32 %b) {
  call void @use(ptr null)
  %r = add i32 %a, %b
  ret i32 %r
}
