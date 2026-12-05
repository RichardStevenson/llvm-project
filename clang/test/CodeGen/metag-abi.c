// RUN: %clang_cc1 -triple metag -emit-llvm -o - %s | FileCheck %s

// Aggregates are passed as words in the argument slots and returned in one
// or two registers, as the vendor GCC 4.2.4 port does; the backend places
// an array of words so that it ends on an even slot, in reverse order.

struct W1 { int a; };
struct W2 { int a[2]; };
struct W3 { int a[3]; };
struct C5 { char c[5]; };
struct E0 { };

// CHECK-LABEL: define{{.*}} void @a_w1(i32 %s.coerce)
void a_w1(struct W1 s) {}

// CHECK-LABEL: define{{.*}} void @a_w2([2 x i32] %s.coerce)
void a_w2(struct W2 s) {}

// CHECK-LABEL: define{{.*}} void @a_w3([3 x i32] %s.coerce)
void a_w3(struct W3 s) {}

// The size decides, not the members.
// CHECK-LABEL: define{{.*}} void @a_c5(i32 noundef %k, [2 x i32] %s.coerce)
void a_c5(int k, struct C5 s) {}

// CHECK-LABEL: define{{.*}} void @a_e0(i32 noundef %k, i32 noundef %m)
void a_e0(int k, struct E0 s, int m) {}

// CHECK-LABEL: define{{.*}} void @a_cf([2 x i32] noundef %c.coerce)
void a_cf(_Complex float c) {}

// CHECK-LABEL: define{{.*}} i32 @r_w1()
struct W1 r_w1(void) { struct W1 s = {1}; return s; }

// CHECK-LABEL: define{{.*}} i64 @r_w2()
struct W2 r_w2(void) { struct W2 s = {{1, 2}}; return s; }

// CHECK-LABEL: define{{.*}} i64 @r_c5()
struct C5 r_c5(void) { struct C5 s = {{1}}; return s; }

// CHECK-LABEL: define{{.*}} void @r_w3(ptr {{.*}}sret(%struct.W3) align 4 %agg.result)
struct W3 r_w3(void) { struct W3 s = {{1, 2, 3}}; return s; }

// CHECK-LABEL: define{{.*}} void @r_cd(ptr {{.*}}sret({ double, double }) align 8 %agg.result
_Complex double r_cd(_Complex double c) { return c; }

// va_list is one pointer that steps down: by a word, or by the size and then
// to a multiple of eight for anything larger.
// CHECK-LABEL: define{{.*}} i64 @v_ll(i32 noundef %n, ...)
// CHECK:       %ap = alloca ptr, align 4
// CHECK:       call void @llvm.va_start.p0(ptr %ap)
// CHECK:       %ap.cur = load ptr, ptr %ap, align 4
// CHECK-NEXT:  %ap.next = getelementptr i8, ptr %ap.cur, i32 -4
// CHECK-NEXT:  store ptr %ap.next, ptr %ap, align 4
// CHECK-NEXT:  load i32, ptr %ap.next, align 4
// CHECK:       %ap.next2 = getelementptr i8, ptr %ap.cur1, i32 -8
// CHECK-NEXT:  %ap.aligned = call ptr @llvm.ptrmask.p0.i32(ptr %ap.next2, i32 -8)
// CHECK-NEXT:  store ptr %ap.aligned, ptr %ap, align 4
// CHECK-NEXT:  load i64, ptr %ap.aligned
// CHECK:       %ap.next4 = getelementptr i8, ptr %ap.cur3, i32 -12
// CHECK-NEXT:  %ap.aligned5 = call ptr @llvm.ptrmask.p0.i32(ptr %ap.next4, i32 -8)
// CHECK-NEXT:  store ptr %ap.aligned5, ptr %ap, align 4
long long v_ll(int n, ...) {
  __builtin_va_list ap;
  long long r;
  __builtin_va_start(ap, n);
  r = __builtin_va_arg(ap, int);
  r += __builtin_va_arg(ap, long long);
  r += __builtin_va_arg(ap, struct W3).a[2];
  __builtin_va_end(ap);
  return r;
}
