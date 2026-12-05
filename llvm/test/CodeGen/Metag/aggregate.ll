; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; Structs arrive as arrays of words: a value of more than one word ends on an even argument slot with its words in reverse slot order, and may run from the registers onto the stack. Two words come back in D0Re0 and D1Re0, more through a pointer in the first slot, which is also returned in D0Re0.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

declare i32 @ext3([3 x i32])
declare void @extmix(i32, [2 x i32], i64, [5 x i32])
declare void @extbig(ptr sret([3 x i32]), i32)

; CHECK-LABEL: _two_first:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @two_first([2 x i32] %s) {
  %a = extractvalue [2 x i32] %s, 0
  %b = extractvalue [2 x i32] %s, 1
  %r = sub i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _two_after_int:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Ar4, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @two_after_int(i32 %x, [2 x i32] %s) {
  %a = extractvalue [2 x i32] %s, 0
  %b = extractvalue [2 x i32] %s, 1
  %r = sub i32 %a, %b
  ret i32 %r
}
; CHECK-LABEL: _three:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar3
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Ar4, D0Re0
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @three([3 x i32] %s) {
  %a = extractvalue [3 x i32] %s, 0
  %b = extractvalue [3 x i32] %s, 1
  %c = extractvalue [3 x i32] %s, 2
  %t = sub i32 %a, %b
  %r = shl i32 %t, %c
  ret i32 %r
}
; CHECK-LABEL: _straddle:
; CHECK:       GETD{{[[:space:]]+}}D0Re0, [A0StP+#-4]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Ar2, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, D0Ar2, D0Re0
; CHECK-NEXT:  LSL{{[[:space:]]+}}D0Re0, D0Re0, D0Ar6
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @straddle(i32 %p, i32 %q, i32 %u, i32 %v, [3 x i32] %s) {
  %a = extractvalue [3 x i32] %s, 0
  %b = extractvalue [3 x i32] %s, 1
  %c = extractvalue [3 x i32] %s, 2
  %t = sub i32 %a, %b
  %r = shl i32 %t, %c
  ret i32 %r
}
; CHECK-LABEL: _pass_three:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #11
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #10
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #12
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _ext3
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-8]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #8
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @pass_three() {
  %r = call i32 @ext3([3 x i32] [i32 10, i32 11, i32 12])
  ret i32 %r
}
; CHECK-LABEL: _pass_mix:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #32
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-32], D1RtP
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #44
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-8], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #43
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-12], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #42
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #41
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-20], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #40
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-24], D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Re0, #21
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar4, #20
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar3, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar6, #51
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar5, D0Ar2
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _extmix
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-32]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #32
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @pass_mix() {
  call void @extmix(i32 1, [2 x i32] [i32 20, i32 21], i64 4294967347, [5 x i32] [i32 40, i32 41, i32 42, i32 43, i32 44])
  ret void
}
; CHECK-LABEL: _ret_pair:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Re0, D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i64 @ret_pair(i32 %lo, i32 %hi) {
  %l = zext i32 %lo to i64
  %h = zext i32 %hi to i64
  %s = shl i64 %h, 32
  %r = or i64 %s, %l
  ret i64 %r
}
; CHECK-LABEL: _ret_big:
; CHECK:       MOV{{[[:space:]]+}}D0Re0, D1Ar1
; CHECK-NEXT:  SETD{{[[:space:]]+}}[D0Re0], D0Ar2
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define void @ret_big(ptr sret([3 x i32]) %out, i32 %a) {
  store i32 %a, ptr %out
  ret void
}
; CHECK-LABEL: _call_big:
; CHECK:       ADD{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  SETD{{[[:space:]]+}}[A0StP+#-16], D1RtP
; CHECK-NEXT:  SUB{{[[:space:]]+}}D0Re0, A0StP, #12
; CHECK-NEXT:  MOV{{[[:space:]]+}}D1Ar1, D0Re0
; CHECK-NEXT:  MOV{{[[:space:]]+}}D0Ar2, #7
; CHECK-NEXT:  CALLR{{[[:space:]]+}}D1RtP, _extbig
; CHECK-NEXT:  GETD{{[[:space:]]+}}D0Re0, [A0StP+#-12]
; CHECK-NEXT:  GETD{{[[:space:]]+}}D1RtP, [A0StP+#-16]
; CHECK-NEXT:  SUB{{[[:space:]]+}}A0StP, A0StP, #16
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, D1RtP
define i32 @call_big() {
  %t = alloca [3 x i32]
  call void @extbig(ptr sret([3 x i32]) %t, i32 7)
  %r = load i32, ptr %t
  ret i32 %r
}
