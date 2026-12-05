// An aggregate argument travels as one value per word, so a very large one
// passed by value is refused instead of being carried that way.

// RUN: %clang_cc1 -triple metag -emit-llvm -o - %s -DWORDS=1024 | FileCheck %s
// RUN: not %clang_cc1 -triple metag -emit-llvm -o /dev/null %s -DWORDS=1025 2>&1 | FileCheck --check-prefix=ERR %s

struct big { int w[WORDS]; };
int take(struct big b);
int give(struct big *p) { return take(*p); }

// CHECK: call i32 @take([1024 x i32]
// ERR: error: an argument of more than 4096 bytes passed by value is not supported for this target
