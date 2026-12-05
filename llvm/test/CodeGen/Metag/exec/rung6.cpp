//===-- rung6.cpp - rung 6: C++ that needs a runtime ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// What rung 3 left out: global objects with constructors and destructors,
// local statics, the heap (new, delete, arrays, placement), destructors run
// at exit, and the object model behind them (deleting destructors, thunks,
// virtual bases, pointers to members).  Integer only, no exceptions, no
// RTTI, no library.  Built for the target with the compiler under test and
// linked with cxxrt.c, and for the host with the host compiler
// (-DHOST_BUILD); both must report the same events in the same order.
//
//===----------------------------------------------------------------------===//

#include "harness.h"

#ifdef HOST_BUILD
#include <cstdlib>
#include <new>
using usize = std::size_t;
#else
using usize = decltype(sizeof(0));
inline void *operator new(usize, void *P) noexcept { return P; }
#endif

using i32 = int;
using u32 = unsigned;

#define NOINLINE __attribute__((noinline))

// Every event carries its place in the sequence, so a different order of
// construction or destruction is a different report.
static u32 Seq;
NOINLINE static void ev(u32 What, u32 V) {
  report(0x00008000u + (Seq & 0xfff), (What << 24) | (V & 0xffffff));
  ++Seq;
}

//===----------------------------------------------------------------------===//
// The heap, counted
//===----------------------------------------------------------------------===//

static i32 Live;   // blocks allocated and not yet freed
static u32 Allocs; // blocks ever allocated

#ifdef HOST_BUILD
void *operator new(usize N) {
  ++Live;
  ++Allocs;
  return std::malloc(N ? N : 1);
}
void operator delete(void *P) noexcept {
  if (P) {
    --Live;
    std::free(P);
  }
}
void *operator new[](usize N) { return ::operator new(N); }
void operator delete[](void *P) noexcept { ::operator delete(P); }
void operator delete(void *P, usize) noexcept { ::operator delete(P); }
void operator delete[](void *P, usize) noexcept { ::operator delete(P); }
#else
// The runtime's operator new and delete call these: a first-fit free list
// over a fixed arena, with the block size in a header.
extern "C" {
struct Block {
  u32 Size;
  Block *Next;
};
alignas(8) static unsigned char Arena[24 * 1024];
static u32 ArenaUsed;
static Block *FreeList;

void *malloc(unsigned N) {
  N = (N + 7u) & ~7u;
  Block **Link = &FreeList;
  for (Block *B = FreeList; B; Link = &B->Next, B = B->Next)
    if (B->Size >= N) {
      *Link = B->Next;
      ++Live;
      ++Allocs;
      return B + 1;
    }
  if (ArenaUsed + sizeof(Block) + N > sizeof(Arena))
    return nullptr;
  Block *B = reinterpret_cast<Block *>(Arena + ArenaUsed);
  ArenaUsed += sizeof(Block) + N;
  B->Size = N;
  B->Next = nullptr;
  ++Live;
  ++Allocs;
  return B + 1;
}

void free(void *P) {
  Block *B = static_cast<Block *>(P) - 1;
  B->Next = FreeList;
  FreeList = B;
  --Live;
}

void abort(void) {
  report(0x0000dead, Seq);
  for (;;) {
  }
}
}
#endif

//===----------------------------------------------------------------------===//
// Global objects
//===----------------------------------------------------------------------===//

struct Tracer {
  u32 Id;
  Tracer(u32 I) : Id(I) { ev(1, Id); }
  ~Tracer() { ev(2, Id); }
};

// Declared first, so destroyed last: reports what is still allocated after
// every other destructor has run.
struct Final {
  ~Final() {
    ev(0x7e, static_cast<u32>(Live));
    ev(0x7f, Allocs);
  }
} GFinal;

Tracer G1(1);

NOINLINE static u32 dynInit(u32 X) {
  ev(3, X);
  return X * 5 + 1;
}
u32 GDyn = dynInit(8); // a scalar with a run-time initialiser
Tracer G2(GDyn);       // which a later object depends on

struct K {
  u32 A, B;
};
constexpr K GK{7, 9}; // no constructor call at all

Tracer GArr[3] = {10, 11, 12}; // destroyed 12, 11, 10

// A local static first reached from a global constructor: it is destroyed
// after the object whose constructor reached it.
NOINLINE static Tracer &early() {
  static Tracer T(60);
  return T;
}
Tracer G3(early().Id + 1);

// A global that owns heap memory until exit.
struct Owned {
  u32 *P;
  Owned(u32 N) : P(new u32[N]) {
    for (u32 I = 0; I < N; ++I)
      P[I] = I * I;
    ev(4, P[N - 1]);
  }
  ~Owned() {
    ev(5, P[2]);
    delete[] P;
  }
} GOwned(6);

// Initialised in no fixed order relative to the objects above, so they say
// nothing when constructed and are read later.
struct Quiet {
  u32 V;
  Quiet(u32 X) : V(dynQuiet(X)) {}
  NOINLINE static u32 dynQuiet(u32 X) { return X * 3 + 1; }
};
template <class T> struct Holder {
  static Quiet Inst;
};
template <class T> Quiet Holder<T>::Inst(sizeof(T) == 1 ? 100 : 200);
inline Quiet GInline(77);

//===----------------------------------------------------------------------===//
// Local statics
//===----------------------------------------------------------------------===//

NOINLINE static Tracer &lazy(u32 Id) {
  static Tracer T(Id); // the first caller's Id
  return T;
}

template <class T> NOINLINE T &single() {
  static T Inst{};
  return Inst;
}

struct Counter {
  u32 N = 40;
  u32 next() { return N++; }
};

NOINLINE static u32 onceValue(u32 X) {
  static u32 V = dynInit(X); // run-time initialiser, once
  return V;
}

//===----------------------------------------------------------------------===//
// Heap objects and virtual destructors
//===----------------------------------------------------------------------===//

struct Shape {
  virtual ~Shape() { ev(0x10, 0); }
  virtual u32 area() const = 0;
  virtual u32 kind() const { return 0; }
  u32 twice() const { return area() * 2; }
};

struct Rect : Shape {
  u32 W, H;
  Rect(u32 W, u32 H) : W(W), H(H) {}
  ~Rect() override { ev(0x11, W); }
  u32 area() const override { return W * H; }
  u32 kind() const override { return 1; }
};

struct Square : Rect {
  Square(u32 S) : Rect(S, S) {}
  ~Square() override { ev(0x12, W); }
  u32 kind() const override { return 2; }
};

NOINLINE static Shape *make(u32 Kind, u32 A, u32 B) {
  if (Kind == 2)
    return new Square(A);
  return new Rect(A, B);
}

struct Cell {
  static u32 Made;
  u32 V;
  Cell() : V(++Made) {}
  ~Cell() { ev(0x13, V); }
};
u32 Cell::Made;

//===----------------------------------------------------------------------===//
// Two bases, a virtual base
//===----------------------------------------------------------------------===//

struct Named {
  u32 N = 0x11;
  virtual u32 name() const = 0;
  virtual ~Named() { ev(0x20, N); }
};
struct Sized {
  u32 S = 0x22;
  virtual u32 size() const = 0;
  virtual ~Sized() { ev(0x21, S); }
};
struct Both : Named, Sized {
  u32 X;
  Both(u32 X) : X(X) {}
  ~Both() override { ev(0x22, X); }
  u32 name() const override { return X + N; }
  u32 size() const override { return X * 2 + S; }
};

// Calls through the second base go through a this-adjusting thunk.
NOINLINE static u32 viaSized(const Sized &S) { return S.size(); }
NOINLINE static u32 viaNamed(const Named &N) { return N.name(); }
NOINLINE static void dropSized(Sized *S) { delete S; }

struct VBase {
  u32 B;
  VBase(u32 B) : B(B) { ev(0x30, get()); } // its own get(), not a derived one
  virtual u32 get() const { return B; }
  virtual ~VBase() { ev(0x31, B); }
};
struct Left : virtual VBase {
  u32 L = 5;
  Left() : VBase(1) {}
  u32 get() const override { return B + L; }
};
struct Right : virtual VBase {
  u32 R = 7;
  Right() : VBase(2) {}
  u32 right() const { return B * 100 + R; }
};
struct Diamond : Left, Right {
  Diamond() : VBase(3) {}
  u32 get() const override { return Left::get() * 10 + R; }
};

NOINLINE static u32 viaVBase(const VBase &V) { return V.get(); }
NOINLINE static u32 viaRight(const Right &R) { return R.right(); }

//===----------------------------------------------------------------------===//
// Pointers to members
//===----------------------------------------------------------------------===//

using ShapeFn = u32 (Shape::*)() const;
NOINLINE static u32 callMember(const Shape &S, ShapeFn F) { return (S.*F)(); }
NOINLINE static u32 readMember(const Rect &R, u32 Rect::*M) { return R.*M; }

ShapeFn GFns[3] = {&Shape::area, &Shape::kind, &Shape::twice};

//===----------------------------------------------------------------------===//
// A vector over raw storage, an owning pointer, a type-erased callable
//===----------------------------------------------------------------------===//

template <class T> constexpr T &&mv(T &X) { return static_cast<T &&>(X); }

template <class T> class Own {
  T *P;

public:
  explicit Own(T *P = nullptr) : P(P) {}
  Own(Own &&O) : P(O.P) { O.P = nullptr; }
  Own(const Own &) = delete;
  ~Own() { delete P; }
  T *operator->() const { return P; }
  T &operator*() const { return *P; }
};

template <class T> class Vec {
  T *D = nullptr;
  u32 N = 0, Cap = 0;

  void grow() {
    u32 C = Cap ? Cap * 2 : 2;
    T *ND = static_cast<T *>(::operator new(C * sizeof(T)));
    for (u32 I = 0; I < N; ++I) {
      new (ND + I) T(mv(D[I]));
      D[I].~T();
    }
    ::operator delete(D);
    D = ND;
    Cap = C;
  }

public:
  Vec() = default;
  Vec(const Vec &) = delete;
  ~Vec() {
    while (N)
      D[--N].~T();
    ::operator delete(D);
  }
  void push(T V) {
    if (N == Cap)
      grow();
    new (D + N++) T(mv(V));
  }
  T &operator[](u32 I) { return D[I]; }
  u32 size() const { return N; }
};

class Fn {
  struct Base {
    virtual u32 call(u32) = 0;
    virtual ~Base() {}
  };
  template <class F> struct Impl final : Base {
    F Func;
    Impl(F Func) : Func(Func) {}
    u32 call(u32 X) override { return Func(X); }
  };
  Base *P;

public:
  template <class F> Fn(F Func) : P(new Impl<F>(Func)) {}
  Fn(Fn &&O) : P(O.P) { O.P = nullptr; }
  ~Fn() { delete P; }
  u32 operator()(u32 X) { return P->call(X); }
};

NOINLINE static u32 applyAll(Vec<Fn> &Fs, u32 X) {
  for (u32 I = 0; I < Fs.size(); ++I)
    X = Fs[I](X);
  return X;
}

//===----------------------------------------------------------------------===//

extern "C" int main() {
  ev(0x40, GK.A * 16 + GK.B);
  ev(0x41, GDyn);
  ev(0x42, Holder<char>::Inst.V);
  ev(0x43, Holder<int>::Inst.V);
  ev(0x44, GInline.V);
  ev(0x45, static_cast<u32>(Live)); // GOwned's array

  // Local statics.
  ev(0x50, lazy(50).Id);
  ev(0x51, lazy(51).Id);
  ev(0x52, early().Id);
  ev(0x53, single<Counter>().next());
  ev(0x54, single<Counter>().next());
  ev(0x55, onceValue(3));
  ev(0x56, onceValue(4));

  // Heap objects, deleted through the base.
  {
    Shape *A = make(1, 3, 4), *B = make(2, 5, 0);
    ev(0x60, A->area() * 100 + B->area());
    ev(0x61, A->kind() * 16 + B->kind());
    for (ShapeFn F : GFns)
      ev(0x62, callMember(*B, F));
    ev(0x63, readMember(*static_cast<Rect *>(A), &Rect::H));
    ev(0x64, static_cast<u32>(Live));
    delete A;
    delete B;
    ev(0x65, static_cast<u32>(Live));
  }

  // An array with destructors: the count is kept ahead of the elements.
  {
    Cell *C = new Cell[5];
    ev(0x68, C[0].V * 16 + C[4].V);
    delete[] C; // 5, 4, 3, 2, 1
    Cell *One = new Cell;
    ev(0x69, One->V);
    delete One;
    Shape *None = nullptr;
    delete None;
    ev(0x6a, static_cast<u32>(Live));
  }

  // Two bases and a virtual base.
  {
    Both *B = new Both(9);
    ev(0x70, viaNamed(*B));
    ev(0x71, viaSized(*B));
    dropSized(B); // the deleting destructor, reached through a thunk
    Diamond D;
    ev(0x72, viaVBase(D));
    ev(0x73, viaRight(D));
    ev(0x74, D.Left::get());
    Left L;
    ev(0x75, viaVBase(L));
  }

  // Containers.
  {
    Vec<Own<Shape>> Shapes;
    for (u32 I = 1; I <= 5; ++I)
      Shapes.push(Own<Shape>(make(1 + (I & 1), I, I + 1)));
    u32 Sum = 0;
    for (u32 I = 0; I < Shapes.size(); ++I)
      Sum = Sum * 3 + Shapes[I]->area() + Shapes[I]->kind();
    ev(0x78, Sum);
    ev(0x79, static_cast<u32>(Live));

    Vec<Fn> Fs;
    u32 Bias = 17;
    Fs.push(Fn([](u32 X) { return X * 3; }));
    Fs.push(Fn([Bias](u32 X) { return X + Bias; }));
    Fs.push(Fn([&Bias](u32 X) { return X ^ (Bias << 4); }));
    Bias = 5;
    ev(0x7a, applyAll(Fs, 11));
    ev(0x7b, static_cast<u32>(Live));
  }
  ev(0x7c, static_cast<u32>(Live));
  ev(0x7d, Allocs);
  return static_cast<int>(Seq);
}
