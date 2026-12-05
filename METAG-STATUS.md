# Imagination META backend: status

Measured 2026-12-05. Everything marked **[emulator]** was run in a META core
emulator (a QEMU build with a META 2.1 core model, no network); nothing here
ran on hardware.

## What this is

| | |
|---|---|
| LLVM | 23.1.7, tag `llvmorg-23.1.7` (commit `6532c2154`), shallow clone |
| Branch | `metag/23.1.7`; tags `rung-0` … `rung-3` mark the commit at which each rung first passed |
| Triple | `metag` (`llc -mtriple=metag`, `clang --target=metag`) |
| Output | assembly text only, for the existing GNU assembler (binutils 2.30 `metag-linux-as`) and linker |
| Build | `-DLLVM_TARGETS_TO_BUILD="" -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Metag -DLLVM_ENABLE_PROJECTS=clang` |

Size of the new target, in lines:

| Part | Files | Lines |
|---|---:|---:|
| Edits to existing LLVM and Clang files (first commit: triple, data layout, runtime-library entry, build lists, Clang target table) | 7 | 30 |
| Backend, `llvm/lib/Target/Metag/` (TableGen 450, C++ 2,223, CMake 88) | 36 | 2,761 |
| Clang target, `clang/lib/Basic/Targets/Metag.{h,cpp}` | 2 | 112 |
| Text tests, `llvm/test/CodeGen/Metag/*.ll` | 8 | 535 |
| Execution tests and runner, `llvm/test/CodeGen/Metag/exec/` | 40 | 1,987 |

The backend covers what was asked and no more: move, add, subtract, logic,
shifts, multiply, compare, conditional and unconditional branch, call and
return, 32/16/8-bit load and store with base plus offset, and 32-bit
constants. There is no MiniM, conditional execution, hardware loop, DSP form,
64-bit paired access, object-file writer, debug information or performance
work.

## The ladder

Each rung builds the same source with the reference compiler (gcc 4.2.4 with
Imagination's META port, `-mno-minim`) and with this compiler, runs both
images in the emulator and compares every value the program reports.

| Rung | What | Result |
|---|---|---|
| 0 | `llc` turns an empty function into a file the assembler accepts | **pass**, assembled with `metag-linux-as` |
| 1 | 51 leaf integer functions (arithmetic, shifts, compares, loops, no memory), 900 input pairs each | **pass [emulator]**: 52 of 52 reports identical at clang `-O0`, `-O1`, `-O2`, `-Os` |
| 2a | Loads, stores, frames (one of 10,000 bytes), 64-bit values, narrow types, struct return through a pointer, function pointers, 8- and 10-argument calls; clang-built code calling gcc-built code and the reverse | **pass [emulator]**: 33 of 33 reports identical at `-O0`, `-O1`, `-O2`, `-Os` |
| 2b | The 33 kernels of an external bench file, read in place | **pass [emulator]**: 33 of 33 checksums identical for every pairing of gcc `-O1`/`-O2` with clang `-O0`/`-O1`/`-O2`/`-Os` |
| 3 | A freestanding C++17 file (`exec/rung3.cpp`: templates, lambdas, `constexpr` tables, a fixed-point class with overloaded operators driving oscillators, virtual calls, structured bindings, fold expressions; `-fno-exceptions -fno-rtti`, no heap, integers only) built with `clang++`, against a host build of the same file | **pass [emulator]**: 26 of 26 reports identical to the host's at `-O0`, `-O1`, `-O2`, `-Os` |

Outside the ladder, eight more pairs in `exec/extra/` pass **[emulator]** at
all four levels: software floating point through the runtime's routines,
64-bit variable shifts, compares and selects, a dense switch, computed goto,
bit-fields and narrow members, a call to a gcc-built variadic function,
values kept across many calls, bit tricks with division by constants and a
struct copy.

The runner also has a self-check (`--self-check`: both halves built by gcc, at
`-O1` and `-O2`); rungs 1, 2a and 2b pass it, so the C tests do not depend on
the optimisation level.

### Running it

`llvm/test/CodeGen/Metag/exec/run-exec.sh` takes every tool and address as an
argument (its header lists them): the emulator command, the loader-image tool,
load and stack addresses, the report port, assembler, linker, the reference
compiler, `llc`, `clang`, and the kernels file for rung 2b.

    run-exec.sh --work DIR --llc …/llc --clang …/clang --ref-cc "…/xgcc -B… -mno-minim" \
      --as …/metag-linux-as --ld …/metag-linux-ld --lib1funcs …/lib1funcs.asm \
      --mkldr CMD --load ADDR --stack ADDR --emu "CMD … -ldr" --emu-env "…" \
      --report-port ADDR --kernels FILE.c   0 1 2 kernels 3 extra gaps

Text tests: `llvm-lit llvm/test/CodeGen/Metag` (8 of 8 pass).

Flags clang needs on every compile, because no driver defaults were edited:
`--target=metag -fno-integrated-as` (there is no integrated assembler; without
it clang emits `.addrsig`, which the assembler rejects) and `-funsigned-char`
(plain `char` is unsigned in the reference compiler's ABI). The tests also use
`-ffreestanding -fno-builtin`.

## Failures, each with its smallest source

These are the six pairs in `exec/gaps/` (run them with the rung name `gaps`).

**1. A two-word struct passed by value: image under test does not finish
[emulator].**

    struct P { int a, b; };
    int f(struct P p, int k) { return p.a * 3 + p.b + k; }

The reference compiler passes the two words in argument registers (`a` in
D0Ar2, `b` in D1Ar1, `k` in D1Ar3). Clang's default lowering, used here,
passes a pointer to a copy, so the callee dereferences `b`.

**2. A two-word struct returned by value: does not finish [emulator].**

    struct P { int a, b; };
    struct P g(int x) { struct P p; p.a = x; p.b = x * 2; return p; }

The reference compiler returns it in D0Re0 and D1Re0; the default lowering
returns through a hidden pointer the gcc-built caller never supplied.

**3. A five-word struct passed by value: does not finish [emulator].**

    struct B { int v[5]; };
    int h(struct B b, int k) { return b.v[0] + b.v[4] + k; }

The reference compiler spreads the words over the argument slots in reverse
order (`v[0]` in D0Ar6 … `v[4]` in D0Ar2) and puts `k` on the stack.

Structs passed between clang-built functions work (rung 3 does it); the
failure is only across the two compilers. Structs passed by pointer and
returned through a pointer work in both directions (rung 2a).

**4. Defining a variadic function: compile-time fatal error** (`Metag:
variadic functions are not supported`). Calling one built by gcc passes.

    #include <stdarg.h>
    int sum(int n, ...) { va_list ap; int s = 0; va_start(ap, n);
      while (n--) s += va_arg(ap, int); va_end(ap); return s; }

**5. A variable-length array or `alloca`: compile-time fatal error** (`Metag:
variable-sized stack objects are not supported`).

    int vla(int n) { int a[n]; int i, s = 0; for (i = 0; i < n; i++) a[i] = i * i;
      for (i = 0; i < n; i++) s += a[i]; return s; }

**6. Inline assembly with a register constraint: compile error** (`could not
allocate output register for constraint 'r'`). Inline assembly without
operands is passed through as text.

    int ia(int a) { int r; __asm__("ADD %0, %1, #5" : "=r"(r) : "r"(a)); return r; }

Not failures of the compiler, but limits that were met:

- 64-bit division needs `__udivdi3` and friends, which the test runtime does
  not have (the reference build fails to link in the same way).
- A stack frame larger than 64K is a fatal error by design.
- C++ static constructors and guarded local statics need start-up and runtime
  support that the test start-up code does not provide; rung 3 uses neither.

Not tested at all: `long long` or `double` in a variadic call, nested
functions, anything with exceptions or RTTI, MiniM interworking, thread-local
storage, position-independent code.

## Rung-2 kernels against gcc 4.2.4

**[emulator]** Instruction counts come from the emulator's deterministic mode,
in which the core's timer advances by one microsecond per 1,000 instructions
executed; the harness checks this on every run with a calibration loop of
known length (3,000,001 and 12,000,001 instructions, both read back as exactly
1,000 instructions a tick, in both images). Counts are therefore rounded to
1,000, which is coarse for the shortest kernels. Each count includes the same
gcc-built driver around the kernel. Bytes are the size of each function.

| id | kernel | checksum (both) | gcc -O2 instr | clang -O2 instr | ratio | gcc -O1 instr | clang -Os instr | gcc -O2 bytes | clang -O2 bytes | clang -Os bytes |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | `k_empty` | 2eab2616 | 1,000,000 | 1,200,000 | 1.20 | 1,000,000 | 1,200,000 | 56 | 48 | 48 |
| 1 | `k_mul32` | 24684761 | 800,000 | 2,400,000 | 3.00 | 800,000 | 2,200,000 | 56 | 124 | 116 |
| 2 | `k_mul64` | b8e887bc | 1,160,000 | 1,220,000 | 1.05 | 1,160,000 | 1,220,000 | 132 | 136 | 136 |
| 3 | `k_mulhi` | 7f381e39 | 1,200,000 | 1,200,000 | 1.00 | 1,150,000 | 1,200,000 | 168 | 192 | 192 |
| 4 | `k_div` | b5c36271 | 3,458,000 | 3,498,000 | 1.01 | 3,438,000 | 3,498,000 | 144 | 132 | 132 |
| 5 | `k_div10` | 70c5dc05 | 4,039,000 | 4,039,000 | 1.00 | 4,039,000 | 4,039,000 | 120 | 104 | 104 |
| 6 | `k_shift` | 00000000 | 2,000,000 | 2,000,000 | 1.00 | 2,200,000 | 2,000,000 | 88 | 68 | 68 |
| 7 | `k_add64` | eaf9c421 | 1,300,000 | 1,700,000 | 1.31 | 1,100,000 | 1,700,000 | 92 | 132 | 124 |
| 8 | `k_branch` | f0a247c2 | 1,400,000 | 1,900,000 | 1.36 | 1,200,000 | 1,900,000 | 52 | 104 | 104 |
| 9 | `k_call` | 00051540 | 900,000 | 900,000 | 1.00 | 900,000 | 900,000 | 64 | 72 | 72 |
| 10 | `k_ldb` | 018de586 | 820,000 | 1,229,000 | 1.50 | 820,000 | 1,229,000 | 72 | 100 | 96 |
| 11 | `k_stb` | 000000ff | 1,229,000 | 1,434,000 | 1.17 | 1,025,000 | 1,434,000 | 88 | 108 | 108 |
| 12 | `k_ldw` | 0d0d9000 | 616,000 | 1,230,000 | 2.00 | 615,000 | 1,229,000 | 68 | 100 | 96 |
| 13 | `k_stw` | 000007ff | 615,000 | 1,434,000 | 2.33 | 616,000 | 1,434,000 | 80 | 116 | 116 |
| 14 | `k_memcpy` | 965c8068 | 48,000 | 64,000 | 1.33 | 48,000 | 65,000 | 44 | 52 | 52 |
| 15 | `k_memset` | 26471e03 | 22,000 | 43,000 | 1.95 | 22,000 | 43,000 | 48 | 44 | 44 |
| 16 | `k_copyw` | 61750d77 | 14,000 | 15,000 | 1.07 | 14,000 | 14,000 | 100 | 128 | 128 |
| 17 | `k_setw` | fbf2252d | 12,000 | 12,000 | 1.00 | 11,000 | 13,000 | 76 | 76 | 76 |
| 18 | `k_fadd` | 447a3e7d | 243,000 | 250,000 | 1.03 | 244,000 | 255,000 | 104 | 116 | 116 |
| 19 | `k_fmul` | 41958f72 | 205,000 | 201,000 | 0.98 | 204,000 | 207,000 | 124 | 132 | 132 |
| 20 | `k_fdiv` | 3ec0e9b7 | 200,000 | 199,000 | 0.99 | 200,000 | 201,000 | 124 | 132 | 132 |
| 21 | `k_dadd` | 15d188df | 224,000 | 241,000 | 1.08 | 225,000 | 247,000 | 132 | 184 | 172 |
| 22 | `k_dmul` | 33450400 | 210,000 | 210,000 | 1.00 | 209,000 | 212,000 | 164 | 228 | 216 |
| 23 | `k_mac` | ae41398c | 512,000 | 554,000 | 1.08 | 512,000 | 553,000 | 180 | 224 | 216 |
| 24 | `k_fir` | 02f227d8 | 453,000 | 559,000 | 1.23 | 455,000 | 558,000 | 148 | 212 | 204 |
| 25 | `k_fill565` | d37fc000 | 9,000 | 15,000 | 1.67 | 8,000 | 16,000 | 36 | 40 | 36 |
| 26 | `k_blit565` | 7ff5a200 | 10,000 | 18,000 | 1.80 | 10,000 | 21,000 | 32 | 48 | 44 |
| 27 | `k_crc32` | 5373c85b | 81,000 | 101,000 | 1.25 | 89,000 | 118,000 | 168 | 180 | 212 |
| 28 | `k_mix` | fff82f2f | 32,000 | 36,000 | 1.12 | 23,000 | 37,000 | 108 | 124 | 120 |
| 29 | `k_sha256` | c481b26b | 582,000 | 632,000 | 1.09 | 563,000 | 649,000 | 716 | 856 | 832 |
| 30 | `k_mix2` | fff82f2f | 23,000 | 36,000 | 1.57 | 22,000 | 37,000 | 72 | 124 | 120 |
| 31 | `k_fill565u` | c19f781f | 7,000 | 7,000 | 1.00 | 7,000 | 8,000 | 100 | 92 | 92 |
| 32 | `k_div10m` | a0bb1418 | 2,500,000 | 2,600,000 | 1.04 | 2,500,000 | 2,600,000 | 144 | 168 | 168 |
| | **all** | | 25,924,000 | 31,177,000 | 1.20 | 25,429,000 | 31,037,000 | 3900 | 4696 | 4624 |

Totals for every pairing (instructions executed; `.text` bytes of the kernels
object):

| | clang `-O0` | clang `-O1` | clang `-O2` | clang `-Os` |
|---|---:|---:|---:|---:|
| instructions, against gcc `-O2` (25,924,000) | 58,453,000 (2.25) | 31,200,000 (1.20) | 31,177,000 (1.20) | 31,037,000 (1.20) |
| instructions, against gcc `-O1` (25,429,000) | 58,452,000 (2.30) | 31,199,000 (1.23) | 31,177,000 (1.23) | 31,037,000 (1.22) |
| `.text` bytes, against gcc `-O2` (3,912; gcc `-O1` is 3,776) | 6,832 (1.75) | 4,764 (1.22) | 4,708 (1.20) | 4,636 (1.19) |

So at `-O2` this backend's code is 20 % larger and executes 20 % more
instructions than gcc 4.2.4 `-O2` over the 33 kernels, with identical
results. Clang `-O2` also moves 992 more bytes into `.rodata` than gcc does
(1,280 against 288). The spread is wide: 0.98 to 3.00 a kernel. The worst
cases show what the deliberately simple design costs:

- `k_mul32` (3.00), `k_ldw`, `k_stw` (2.0 to 2.3): gcc uses the hardware loop
  counter (`TXRPT`/`BR`) and post-increment addressing; here loops count and
  compare, and a boolean carried round a loop is built with a branch and
  tested again.
- `k_add64`, `k_branch`: no flag-setting arithmetic (`ADDS`) and no add with
  carry; a 64-bit add is two adds, a compare and a branch.
- `k_ldb`, `k_blit565`, `k_fill565`, `k_mix2`: no post-increment or
  register-indexed store forms, and only eight allocatable registers.

## How the two awkward parts were handled

### The upward-growing stack

`TargetFrameLowering` is created with `StackGrowsUp`, 8-byte alignment. On
entry A0StP points one past the caller's frame, and the return address is in
D1RtP (nothing is pushed by the call).

- Prologue: `ADD A0StP, A0StP, #size`; epilogue: `SUB A0StP, A0StP, #size`.
  Leaf functions with no stack objects have neither.
- Every local, spill slot and saved register is addressed at a **negative
  offset from A0StP** (`[A0StP+#-n]`). There is no frame pointer.
- Incoming stack arguments are fixed objects below the entry stack pointer:
  the seventh argument word is at entry A0StP − 4, the eighth at − 8, and so
  on. Outgoing ones are written to the same places at the top of the caller's
  frame, which is reserved in the prologue (no stack adjustment around calls).
- Callee-saved registers (D0.5 to D0.7, D1.5 to D1.7, and D1RtP in any
  function that makes a call) are saved with ordinary `SETD`/`GETD`.
- Offsets the load and store forms cannot reach, and addresses of far locals,
  go through A0.2, which is reserved as a scratch register:
  `MOV A0.2, A0StP; SUB A0.2, A0.2, #n; GETD Dx, [A0.2]`.
- The address of a local is `SUB Dx, A0StP, #n` (or `MOV` plus `SUB` when `n`
  is above 255).

Checked by rung 2a in both call directions, including a 10,000-byte frame,
recursion, ten-argument calls and callbacks.

### The data-unit restriction

A META data operation needs its operands in one data unit. The scheme chosen
is the simplest correct one: **every general value lives in D0**.

- The only register class the allocator hands out for values is D0Re0, D0Ar2,
  D0Ar4, D0Ar6, D0FrT, D0.5, D0.6, D0.7 (eight registers, three of them
  callee-saved). Every arithmetic, logic, shift, compare, load and store
  instruction is defined on that class alone, so a cross-unit operation
  cannot be formed.
- D1 registers appear only where the calling convention names them (arguments
  in D1Ar1, D1Ar3, D1Ar5; the high half of a 64-bit result in D1Re0; the
  return address in D1RtP). They are reached with a cross-unit `MOV`, which
  is legal, immediately on entry and immediately before a call or return.
- Address registers are not allocated: A0StP is the stack pointer, A0.2 the
  frame scratch, the rest are reserved. Pointers are ordinary D0 values, which
  the load and store forms accept as a base.

The cost is the extra `MOV` at each D1 argument, half the data registers
unused, and no use of the address units' adders; the benefit is that there is
no unit-assignment pass to get wrong. The kernel figures above are with this
scheme.

### Other choices worth knowing

- Calling convention (from what gcc emits): argument words alternate D1Ar1,
  D0Ar2, D1Ar3, D0Ar4, D1Ar5, D0Ar6, then the stack. A 64-bit value takes two
  consecutive slots, high half first, starting at an even slot. Results come
  back in D0Re0 (low) and D1Re0 (high). The callee extends narrow arguments
  itself, because gcc-built callers do not.
- Compares set the flags pseudo-register and are glued to their branch;
  `select` and stored comparison results are built with a short branch.
- No jump tables: a switch becomes compares and branches.
- Division and remainder, 64-bit multiply and shifts, and all floating point
  are calls to the reference toolchain's runtime routines.
- Constants: `MOV #imm` for −32768…65535, `MOVT` for the high half, `ADD` for
  the low half; symbols as `MOVT #HI(sym)` then `ADD #LO(sym)`.

## What the next rung would need

In the order that would unblock real code soonest:

1. **Struct passing and return compatible with gcc** (failures 1 to 3): a
   Clang ABI description for the target that passes small structs as words in
   argument slots (reverse word order, as the reference compiler does) and
   returns two-word structs in D0Re0/D1Re0, plus the matching slot assignment
   in the backend. Without it, clang-built and gcc-built code can only share
   structs by pointer.
2. **Variadic function definitions** (failure 4): spill the six argument
   registers below the incoming stack arguments so `va_arg` walks one
   downward run of words; `va_list` layout must match the reference
   compiler's if `va_list` values cross between the two.
3. **Driver defaults** so the flags above are not needed (unsigned `char`, no
   integrated assembler), and a `MetagToolChain` that runs the GNU assembler
   and linker, so `clang file.c -o file` works.
4. **Variable-sized stack objects** (failure 5): a frame pointer in A0FrP.
5. **Inline assembly register constraints** (failure 6), which existing
   hand-tuned sources for this core use.
6. Then the performance work left out here, in the order the kernel table
   suggests: flag-setting arithmetic and add with carry, post-increment and
   register-indexed addressing, the D1 and address units as allocatable
   classes (which needs a real unit-assignment scheme), hardware loops, and
   MiniM.

gcc 4.2.4 remains the only compiler for anything that ships: this backend has
passed the tests above in an emulator and nothing else.
