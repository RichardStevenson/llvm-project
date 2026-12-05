; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; __builtin_setjmp and __builtin_longjmp.  Clang stores the frame address in
; word 0 of the buffer and the stack pointer in word 2; setjmp stores the
; address of its resume block in word 1, and longjmp reloads all three and
; jumps.  A function that calls setjmp keeps a frame pointer, and every
; callee-saved register it uses is saved, since none survives a longjmp.
;
; RUN: llc -mtriple=metag < %s | FileCheck %s

@buf = global [5 x ptr] zeroinitializer

declare ptr @llvm.frameaddress.p0(i32)
declare ptr @llvm.stacksave.p0()
declare i32 @llvm.eh.sjlj.setjmp(ptr)
declare void @llvm.eh.sjlj.longjmp(ptr)
declare i32 @ext(i32)

; CHECK-LABEL: _setjmp_user:
; The frame pointer, set up although there is no dynamic allocation.
; CHECK:       MOV{{[[:space:]]+}}A0FrP, A0StP
; The resume address goes to word 1.
; CHECK:       MOVT{{[[:space:]]+}}[[R:D[01][A-Za-z0-9.]+]], #HI([[RESUME:\.LBB[0-9_]+]])
; CHECK-NEXT:  ADD{{[[:space:]]+}}[[R]], [[R]], #LO([[RESUME]])
; CHECK-NEXT:  SETD{{[[:space:]]+}}{{\[}}{{D[01][A-Za-z0-9.]+}}+#4{{\]}}, [[R]]
; The first return gives 0.
; CHECK:       MOV{{[[:space:]]+}}{{D[01][A-Za-z0-9.]+}}, #0
; The resume block gives 1, with the frame addressed from A0FrP.
; CHECK:       [[RESUME]]:
; CHECK-NEXT:  MOV{{[[:space:]]+}}{{D[01][A-Za-z0-9.]+}}, #1
define i32 @setjmp_user(i32 %a) {
  %x = call i32 @ext(i32 %a)
  %fa = call ptr @llvm.frameaddress.p0(i32 0)
  store ptr %fa, ptr @buf
  %sp = call ptr @llvm.stacksave.p0()
  %slot = getelementptr inbounds ptr, ptr @buf, i32 2
  store ptr %sp, ptr %slot
  %r = call i32 @llvm.eh.sjlj.setjmp(ptr @buf)
  %s = add i32 %r, %x
  ret i32 %s
}

; CHECK-LABEL: _longjmp_user:
; CHECK:       GETD{{[[:space:]]+}}[[FP:D[01][A-Za-z0-9.]+]], {{\[}}[[B:D[01][A-Za-z0-9.]+]]{{\]}}
; CHECK-NEXT:  GETD{{[[:space:]]+}}[[PC:D[01][A-Za-z0-9.]+]], {{\[}}[[B]]+#4{{\]}}
; CHECK-NEXT:  GETD{{[[:space:]]+}}[[SP:D[01][A-Za-z0-9.]+]], {{\[}}[[B]]+#8{{\]}}
; CHECK-NEXT:  MOV{{[[:space:]]+}}A0FrP, [[FP]]
; CHECK-NEXT:  MOV{{[[:space:]]+}}A0StP, [[SP]]
; CHECK-NEXT:  MOV{{[[:space:]]+}}PC, [[PC]]
define void @longjmp_user() {
  call void @llvm.eh.sjlj.longjmp(ptr @buf)
  unreachable
}
