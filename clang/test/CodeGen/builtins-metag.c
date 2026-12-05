// RUN: %clang_cc1 -triple metag -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple metag -std=gnu89 -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=OPT

// __builtin_dcache_flush(void *) of the reference compiler (GCC 4.2.4 for
// META) becomes the DCACHE instruction with a register holding 0, the form
// that compiler emits ("DCACHE [D1Ar1],D0.4" after "MOV D0.4, #0").

// CHECK-LABEL: define{{.*}} void @flush(
// CHECK: call void asm sideeffect "DCACHE [$0], $1", "r,r,~{memory}"(ptr %{{.*}}, i32 0) #[[ATTR:[0-9]+]]
// CHECK: attributes #[[ATTR]] = {{{.*}}nounwind
void flush(void *p) { __builtin_dcache_flush(p); }

// A loop over the lines of a buffer, as the OS does after a DMA transfer in;
// the flush is neither dropped nor moved out of the loop.
// OPT-LABEL: define{{.*}} void @lines(
// OPT: for.body:
// OPT: call void asm sideeffect "DCACHE [$0], $1", "r,r,~{memory}"(ptr %{{.*}}, i32 0)
// OPT: br i1 {{.*}}label %for.body
void lines(unsigned a, unsigned end) {
  for (; a < end; a += 64)
    __builtin_dcache_flush((void *)a);
}

// A load from the flushed line is made again after the flush (GCC 4.2.4
// keeps the first value; reloading is the safe reading of a flush).
// OPT-LABEL: define{{.*}} i32 @reload(
// OPT: load i32, ptr %p
// OPT: call void asm sideeffect "DCACHE
// OPT: load i32, ptr %p
int reload(int *p) {
  int x = *p;
  __builtin_dcache_flush(p);
  return x + *p;
}
