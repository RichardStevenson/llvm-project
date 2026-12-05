// RUN: %clang_cc1 -triple metag -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple metag -std=gnu89 -fsyntax-only -verify %s

// The reference compiler declares void __builtin_dcache_flush(void *).

void ok(void *p, int *q, unsigned a) {
  __builtin_dcache_flush(p);
  __builtin_dcache_flush(q);
  __builtin_dcache_flush((void *)a);
  __builtin_dcache_flush((char *)p + 64);
}

void qualifiers(const char *c, volatile int *v) {
  __builtin_dcache_flush(c); // expected-warning {{discards qualifiers}}
  __builtin_dcache_flush(v); // expected-warning {{discards qualifiers}}
}

void arity(void *p) {
  __builtin_dcache_flush();     // expected-error {{too few arguments to function call}}
  __builtin_dcache_flush(p, p); // expected-error {{too many arguments to function call}}
}

int result(void *p) {
  return __builtin_dcache_flush(p); // expected-error {{from a function with incompatible result type}}
}
