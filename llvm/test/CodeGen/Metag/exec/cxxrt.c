/*===-- cxxrt.c - the C++ runtime routines Clang-built code calls ---------===*
 *
 * Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
 * See https://llvm.org/LICENSE.txt for license information.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 *
 *===----------------------------------------------------------------------===*
 *
 * What a freestanding C++ program built with -fno-exceptions -fno-rtti (the
 * defaults for this target) needs besides its own code: the constructors of
 * its global objects run before main, guards for local statics, destructors
 * registered to run at exit, and operator new and delete.  Written in C so
 * that either compiler can build it; the names are the Itanium C++ ABI's.
 *
 * The program supplies malloc, free and abort.  The guards are for one
 * thread: a system with threads replaces __cxa_guard_* with locking ones.
 *
 *===----------------------------------------------------------------------===*/

extern void *malloc(unsigned n);
extern void free(void *p);
extern void abort(void);

/* Constructors of global objects: the linker collects their addresses. */
typedef void (*cxxrt_init_fn)(void);
extern cxxrt_init_fn __init_array_start[], __init_array_end[];

void __cxxrt_init(void) {
  cxxrt_init_fn *f;
  for (f = __init_array_start; f != __init_array_end; f++)
    (*f)();
}

/* Destructors of global objects and local statics, newest first. */
#ifndef CXXRT_ATEXIT_MAX
#define CXXRT_ATEXIT_MAX 64
#endif

static struct {
  void (*fn)(void *);
  void *arg;
  void *dso;
} cxxrt_exits[CXXRT_ATEXIT_MAX];
static unsigned cxxrt_nexits;

void *__dso_handle = &__dso_handle;

int __cxa_atexit(void (*fn)(void *), void *arg, void *dso) {
  if (cxxrt_nexits == CXXRT_ATEXIT_MAX)
    return -1;
  cxxrt_exits[cxxrt_nexits].fn = fn;
  cxxrt_exits[cxxrt_nexits].arg = arg;
  cxxrt_exits[cxxrt_nexits].dso = dso;
  cxxrt_nexits++;
  return 0;
}

/* Runs what was registered for one module (dso), or everything (0).  A
   destructor may register more; those run too. */
void __cxa_finalize(void *dso) {
  unsigned i = cxxrt_nexits;
  while (i--) {
    void (*fn)(void *) = cxxrt_exits[i].fn;
    if (fn && (!dso || cxxrt_exits[i].dso == dso)) {
      unsigned before = cxxrt_nexits;
      cxxrt_exits[i].fn = 0;
      fn(cxxrt_exits[i].arg);
      if (cxxrt_nexits != before)
        i = cxxrt_nexits;
    }
  }
}

void __cxxrt_fini(void) { __cxa_finalize(0); }

/* Local statics.  The guard is eight bytes; the first says "constructed"
   (the compiled code tests it before calling here), the second "being
   constructed". */
int __cxa_guard_acquire(char *g) {
  if (g[0])
    return 0;
  if (g[1])
    abort(); /* the initialiser reached its own declaration again */
  g[1] = 1;
  return 1;
}

void __cxa_guard_release(char *g) {
  g[0] = 1;
  g[1] = 0;
}

void __cxa_guard_abort(char *g) { g[1] = 0; }

/* operator new and delete: plain, array and sized. */
void *_Znwj(unsigned n) {
  void *p = malloc(n ? n : 1);
  if (!p)
    abort();
  return p;
}

void *_Znaj(unsigned n) { return _Znwj(n); }

void _ZdlPv(void *p) {
  if (p)
    free(p);
}

void _ZdaPv(void *p) { _ZdlPv(p); }

void _ZdlPvj(void *p, unsigned n) {
  (void)n;
  _ZdlPv(p);
}

void _ZdaPvj(void *p, unsigned n) {
  (void)n;
  _ZdlPv(p);
}

/* The forms that do not throw.  Nothing here throws: the plain forms stop
   the program when memory runs out, these return null. */
void *_ZnwjRKSt9nothrow_t(unsigned n, const void *tag) {
  (void)tag;
  return malloc(n ? n : 1);
}

void *_ZnajRKSt9nothrow_t(unsigned n, const void *tag) {
  (void)tag;
  return malloc(n ? n : 1);
}

void _ZdlPvRKSt9nothrow_t(void *p, const void *tag) {
  (void)tag;
  _ZdlPv(p);
}

void _ZdaPvRKSt9nothrow_t(void *p, const void *tag) {
  (void)tag;
  _ZdlPv(p);
}

/* The forms with an alignment.  The block from malloc is larger by the
   alignment and one pointer; the pointer malloc gave is kept in the word
   below the address handed out. */
void *_ZnwjSt11align_val_t(unsigned n, unsigned align) {
  char *raw, *p;
  if (align < sizeof(void *))
    align = sizeof(void *);
  raw = malloc(n + align + sizeof(void *));
  if (!raw)
    abort();
  p = (char *)(((unsigned)raw + sizeof(void *) + align - 1) & ~(align - 1));
  ((void **)p)[-1] = raw;
  return p;
}

void *_ZnajSt11align_val_t(unsigned n, unsigned align) {
  return _ZnwjSt11align_val_t(n, align);
}

void _ZdlPvSt11align_val_t(void *p, unsigned align) {
  (void)align;
  if (p)
    free(((void **)p)[-1]);
}

void _ZdaPvSt11align_val_t(void *p, unsigned align) {
  _ZdlPvSt11align_val_t(p, align);
}

void _ZdlPvjSt11align_val_t(void *p, unsigned n, unsigned align) {
  (void)n;
  _ZdlPvSt11align_val_t(p, align);
}

void _ZdaPvjSt11align_val_t(void *p, unsigned n, unsigned align) {
  (void)n;
  _ZdlPvSt11align_val_t(p, align);
}

/* A call to a pure or deleted virtual function. */
void __cxa_pure_virtual(void) { abort(); }
void __cxa_deleted_virtual(void) { abort(); }
