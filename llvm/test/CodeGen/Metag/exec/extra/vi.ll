; Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
; See https://llvm.org/LICENSE.txt for license information.
; SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
;
; vi.c with va_arg as an instruction, which Clang does not emit for this
; target; run-exec.sh gives this file to llc in place of Clang's output.

declare void @llvm.va_start(ptr)
declare void @llvm.va_end(ptr)

define i64 @vi(i32 %n, ...) {
entry:
  %ap = alloca ptr
  call void @llvm.va_start(ptr %ap)
  br label %head
head:
  %i = phi i32 [ 0, %entry ], [ %i1, %body ]
  %s = phi i64 [ 0, %entry ], [ %s4, %body ]
  %c = icmp slt i32 %i, %n
  br i1 %c, label %body, label %done
body:
  %a = va_arg ptr %ap, i32
  %ax = sext i32 %a to i64
  %s1 = add i64 %s, %ax
  %l = va_arg ptr %ap, i64
  %s2 = xor i64 %s1, %l
  %d = va_arg ptr %ap, double
  %db = bitcast double %d to i64
  %s3 = add i64 %s2, %db
  %p = va_arg ptr %ap, ptr
  %pv = load i32, ptr %p
  %px = sext i32 %pv to i64
  %s4 = add i64 %s3, %px
  %i1 = add i32 %i, 1
  br label %head
done:
  call void @llvm.va_end(ptr %ap)
  ret i64 %s
}
