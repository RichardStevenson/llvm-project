//===-- rung3.cpp - rung 3: freestanding C++17 ---===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Templates, lambdas, constexpr and a fixed-point class with overloaded
// operators that drives a small oscillator.  Integer only, no heap, no
// exceptions, no RTTI, no library.  Built for the target with the compiler
// under test and for the host with the host compiler (-DHOST_BUILD); both
// must report the same values.
//
//===----------------------------------------------------------------------===//

#include "harness.h"

using i32 = int;
using u32 = unsigned;
using i64 = long long;

#define NOINLINE __attribute__((noinline))

//===----------------------------------------------------------------------===//
// Fixed-point numbers
//===----------------------------------------------------------------------===//

template <int Frac> class Fixed {
  i32 Raw;
  struct RawTag {};
  constexpr Fixed(i32 R, RawTag) : Raw(R) {}

public:
  constexpr Fixed() : Raw(0) {}
  constexpr Fixed(int Whole) : Raw(Whole * (1 << Frac)) {}

  static constexpr Fixed fromRaw(i32 R) { return Fixed(R, RawTag{}); }
  // A 64-bit division: only for constant expressions.
  static constexpr Fixed ratio(i32 N, i32 D) {
    return fromRaw(static_cast<i32>((static_cast<i64>(N) * (1 << Frac)) / D));
  }

  constexpr i32 raw() const { return Raw; }

  constexpr Fixed operator+(Fixed O) const { return fromRaw(Raw + O.Raw); }
  constexpr Fixed operator-(Fixed O) const { return fromRaw(Raw - O.Raw); }
  constexpr Fixed operator-() const { return fromRaw(-Raw); }
  constexpr Fixed operator*(Fixed O) const {
    return fromRaw(static_cast<i32>((static_cast<i64>(Raw) * O.Raw) >> Frac));
  }
  constexpr Fixed operator>>(int N) const { return fromRaw(Raw >> N); }
  constexpr Fixed &operator+=(Fixed O) { return *this = *this + O; }
  constexpr Fixed &operator-=(Fixed O) { return *this = *this - O; }
  constexpr Fixed &operator*=(Fixed O) { return *this = *this * O; }

  constexpr bool operator<(Fixed O) const { return Raw < O.Raw; }
  constexpr bool operator>(Fixed O) const { return Raw > O.Raw; }
  constexpr bool operator==(Fixed O) const { return Raw == O.Raw; }
  constexpr bool operator!=(Fixed O) const { return Raw != O.Raw; }
};

using Q16 = Fixed<16>;

static_assert(Q16(3).raw() == 3 * 65536);
static_assert((Q16(3) * Q16::ratio(1, 2)).raw() == 3 * 32768);
static_assert((Q16(-5) * Q16(7)) == Q16(-35));

//===----------------------------------------------------------------------===//
// A sine table computed by the compiler
//===----------------------------------------------------------------------===//

namespace {

constexpr i64 TwoPiQ28 = 1686629713; // 2 * pi * 2^28

constexpr i64 mulQ28(i64 A, i64 B) { return (A * B) >> 28; }

// Taylor series on [0, pi/2], Q28 in and Q16 out.
constexpr i32 sinQuarter(i64 X) {
  i64 X2 = mulQ28(X, X);
  i64 Term = X, Sum = X;
  Term = mulQ28(Term, X2) / 6;
  Sum -= Term;
  Term = mulQ28(Term, X2) / 20;
  Sum += Term;
  Term = mulQ28(Term, X2) / 42;
  Sum -= Term;
  Term = mulQ28(Term, X2) / 72;
  Sum += Term;
  return static_cast<i32>(Sum >> 12);
}

constexpr i32 sineQ16(unsigned I, unsigned N) {
  unsigned Quarter = N / 4, Q = I / Quarter, R = I % Quarter;
  i64 Step = TwoPiQ28 / N;
  i32 V = sinQuarter((Q & 1) ? Step * (Quarter - R) : Step * R);
  return (Q & 2) ? -V : V;
}

template <unsigned N> struct SineTable {
  i32 V[N];
  constexpr SineTable() : V{} {
    for (unsigned I = 0; I != N; ++I)
      V[I] = sineQ16(I, N);
  }
  constexpr Q16 at(unsigned I) const { return Q16::fromRaw(V[I % N]); }
};

constexpr SineTable<64> Sine;
static_assert(Sine.V[0] == 0);
static_assert(Sine.V[16] > 65500 && Sine.V[16] <= 65536);
static_assert(Sine.V[48] == -Sine.V[16]);
static_assert(Sine.V[8] > 46300 && Sine.V[8] < 46400); // sin(pi/4)

} // namespace

//===----------------------------------------------------------------------===//
// Oscillators
//===----------------------------------------------------------------------===//

// Coupled-form oscillator: two multiplies and two adds a sample.
template <typename T> class Coupled {
  T X, Y, Eps;

public:
  constexpr Coupled(T Amp, T Eps) : X(Amp), Y(), Eps(Eps) {}
  T step() {
    X -= Eps * Y;
    Y += Eps * X;
    return Y;
  }
};

// Phase accumulator reading the table with linear interpolation.
class TableOsc {
  u32 Phase = 0, Inc;

public:
  constexpr explicit TableOsc(u32 Inc) : Inc(Inc) {}
  Q16 step() {
    unsigned Idx = Phase >> 26; // 64 entries
    Q16 Frac = Q16::fromRaw(static_cast<i32>((Phase >> 10) & 0xffff));
    Q16 A = Sine.at(Idx), B = Sine.at(Idx + 1);
    Phase += Inc;
    return A + (B - A) * Frac;
  }
};

//===----------------------------------------------------------------------===//
// Templates and lambdas
//===----------------------------------------------------------------------===//

template <typename T, unsigned N> class Ring {
  T Buf[N]{};
  unsigned Head = 0;

public:
  void push(T V) {
    Buf[Head] = V;
    Head = (Head + 1) % N;
  }
  template <typename F> void forEach(F &&Fn) const {
    for (unsigned I = 0; I != N; ++I)
      Fn(Buf[(Head + I) % N]);
  }
};

template <typename T> struct IsFixed {
  static constexpr bool Value = false;
};
template <int F> struct IsFixed<Fixed<F>> {
  static constexpr bool Value = true;
};

template <typename T> constexpr u32 bits(T V) {
  if constexpr (IsFixed<T>::Value)
    return static_cast<u32>(V.raw());
  else if constexpr (sizeof(T) > 4)
    return static_cast<u32>(V) ^
           static_cast<u32>(static_cast<unsigned long long>(V) >> 32) * 31u;
  else
    return static_cast<u32>(V);
}

template <typename... Ts> constexpr auto sumAll(Ts... Vs) { return (Vs + ...); }
static_assert(sumAll(1, 2, 3, 4) == 10);

struct MinMax {
  Q16 Lo, Hi;
};

template <typename T, unsigned N> MinMax minMax(const Ring<T, N> &R) {
  bool First = true;
  MinMax M;
  R.forEach([&](T V) {
    if (First || V < M.Lo)
      M.Lo = V;
    if (First || V > M.Hi)
      M.Hi = V;
    First = false;
  });
  return M;
}

// Returns a closure that owns its gain.
constexpr auto makeScaler(Q16 Gain) {
  return [Gain](Q16 V) { return V * Gain; };
}

template <typename F, typename T> NOINLINE T applyTwice(F Fn, T V) {
  return Fn(Fn(V));
}

NOINLINE Q16 lerp(Q16 A, Q16 B, Q16 T) { return A + (B - A) * T; }

constexpr u32 mix(u32 H, u32 V) {
  H ^= V;
  H = (H << 5) | (H >> 27);
  return H * 0x01000193u + 0x9e3779b9u;
}

//===----------------------------------------------------------------------===//
// Virtual calls
//===----------------------------------------------------------------------===//

namespace {

struct Shaper {
  virtual Q16 shape(Q16 X) const { return X; }
};

struct Clip final : Shaper {
  Q16 Limit;
  constexpr explicit Clip(Q16 L) : Limit(L) {}
  Q16 shape(Q16 X) const override {
    return X > Limit ? Limit : X < -Limit ? -Limit : X;
  }
};

struct Fold final : Shaper {
  Q16 Limit;
  constexpr explicit Fold(Q16 L) : Limit(L) {}
  Q16 shape(Q16 X) const override {
    if (X > Limit)
      return Limit - (X - Limit);
    if (X < -Limit)
      return -Limit - (X + Limit);
    return X;
  }
};

NOINLINE u32 runChain(const Shaper *const *Chain, unsigned N, Q16 In) {
  u32 H = 0;
  for (unsigned I = 0; I != N; ++I) {
    In = Chain[I]->shape(In);
    H = mix(H, bits(In));
  }
  return H;
}

} // namespace

// A freestanding C++ compiler need not treat main specially, so give it C
// linkage: the start-up code calls it by its plain name.
extern "C" int main() {
  constexpr Q16 Eps = Q16::ratio(1, 10);
  constexpr Q16 Half = Q16::ratio(1, 2);
  constexpr Q16 ThreeQuarters = Q16::ratio(3, 4);

  // 1. The coupled-form oscillator.
  Coupled<Q16> Osc(Q16(1), Eps);
  Ring<Q16, 8> Last;
  u32 H = 0;
  i64 Energy = 0;
  for (int I = 0; I != 512; ++I) {
    Q16 S = Osc.step();
    H = mix(H, bits(S));
    Energy += static_cast<i64>(S.raw()) * S.raw();
    Last.push(S);
    if ((I & 63) == 0)
      report(0x5000 + (I >> 6), bits(S));
  }
  report(0x5010, H);
  report(0x5011, bits(Energy));

  // 2. A lambda with a capture, over a template container.
  Q16 Sum;
  Last.forEach([&Sum](Q16 V) { Sum += V; });
  report(0x5012, bits(Sum));

  // 3. Structured bindings.
  auto [Lo, Hi] = minMax(Last);
  report(0x5013, bits(Lo));
  report(0x5014, bits(Hi));

  // 4. The table oscillator, amplitude-modulated by a slower one.
  TableOsc Carrier(0x06000000u), Mod(0x00480000u);
  H = 0;
  for (int I = 0; I != 300; ++I) {
    Q16 Env = Half + Mod.step() * Half;
    Q16 S = Carrier.step() * Env;
    H = mix(H, bits(S));
    if (I < 4)
      report(0x5020 + I, bits(S));
  }
  report(0x5028, H);

  // 5. Virtual calls through a table of objects.
  Shaper Thru;
  Clip Clipper(Half);
  Fold Folder(ThreeQuarters);
  const Shaper *Chain[] = {&Thru, &Folder, &Clipper, &Thru};
  H = 0;
  for (int I = -8; I <= 8; ++I)
    H = mix(H, runChain(Chain, 4, Q16::fromRaw(I * 16000)));
  report(0x5030, H);

  // 6. Folds and constexpr values.
  constexpr auto K = sumAll(1, 2, 3, Q16(4).raw());
  report(0x5040, bits(K));
  report(0x5041, bits(sumAll(Q16(1), Half, ThreeQuarters)));
  report(0x5042, bits(sumAll(0x100000000LL, 2LL, static_cast<i64>(H))));

  // 7. A closure passed to a template, and a generic lambda.
  auto Scale = makeScaler(ThreeQuarters);
  report(0x5050, bits(applyTwice(Scale, Q16(16))));
  auto Twice = [](auto V) { return V + V; };
  report(0x5051, bits(applyTwice(Twice, 21)));
  report(0x5052, bits(applyTwice(Twice, Half)));

  // 8. Class values through a call that is not inlined.
  H = 0;
  for (int I = 0; I <= 16; ++I)
    H = mix(H, bits(lerp(Q16(-3), Q16(5), Q16::fromRaw(I * 4096))));
  report(0x5060, H);

  return 0;
}
