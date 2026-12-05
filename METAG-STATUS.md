# Imagination META backend: status

Measured 2026-12-05. Everything marked **[emulator]** was run in a META core
emulator (a QEMU build with a META 2.1 core model, no network); nothing here
ran on hardware.

## What this is

| | |
|---|---|
| LLVM | 23.1.7, tag `llvmorg-23.1.7` (commit `6532c2154`), shallow clone |
| Branch | `metag/23.1.7`; tags `rung-0` … `rung-6` mark the commit at which each rung first passed, `abi-gcc-4.2.4` the end of the second round, `cxx-runtime` the commit this report describes |
| Triple | `metag` (`llc -mtriple=metag`, `clang --target=metag`) |
| Output | assembly text only, for the existing GNU assembler (binutils 2.30 `metag-linux-as`) and linker |
| Build | `-DLLVM_TARGETS_TO_BUILD="" -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Metag -DLLVM_ENABLE_PROJECTS=clang` |

Size of the new target, in lines:

| Part | Files | Lines |
|---|---:|---:|
| Edits to existing LLVM and Clang files (triple, data layout, runtime-library entry, build lists, Clang target table, Clang ABI hook-up, record layout, driver defaults) | 16 | 55 added, 3 removed |
| Backend, `llvm/lib/Target/Metag/` (TableGen 450, C++ 2,348, CMake 88) | 36 | 2,886 |
| Clang target, `clang/lib/Basic/Targets/Metag.{h,cpp}` | 2 | 112 |
| Clang ABI description, `clang/lib/CodeGen/Targets/Metag.cpp` | 1 | 138 |
| Clang driver toolchain, `clang/lib/Driver/ToolChains/Metag.{h,cpp}` | 2 | 167 |
| Text tests, `llvm/test/CodeGen/Metag/*.ll` | 10 | 857 |
| Clang tests, `clang/test/{CodeGen/metag-abi.c,Sema/metag-record-layout.c,Driver/metag-toolchain.c}` | 3 | 144 |
| Execution tests and runner, `llvm/test/CodeGen/Metag/exec/` (of which the C++ runtime `cxxrt.c` is 124) | 60 | 3,798 |

The backend covers what was asked and no more: move, add, subtract, logic,
shifts, multiply, compare, conditional and unconditional branch, call and
return, 32/16/8-bit load and store with base plus offset, and 32-bit
constants; and, since the second round, the reference compiler's rules for
structs passed and returned by value, for record layout and for variadic
functions; and, since the third round, driver defaults and what C++ with
global objects, local statics and the heap needs at run time. There is no
MiniM, conditional execution, hardware loop, DSP form,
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
| 4 | Structs by value and returned, in both call directions (`exec/rung4_*`): 22 argument cases (structs of 1 to 8, 12 and 40 words; before and after scalar arguments; two that straddle the register/stack boundary; char, short, 64-bit, double and nested members; a union) and 15 return cases (9 in registers, 6 through a hidden pointer), three seeds each, also through function pointers. The file is built twice, once by each compiler, and every function in one copy calls its twin in the other | **pass [emulator]**: 229 of 229 reports identical at `-O0`, `-O1`, `-O2`, `-Os` |
| 5 | Variadic functions and `va_list`, in both call directions (`exec/rung5_*`): 35 cases reading `int`, `long long`, `double`, pointers and structs of one to five words; named arguments that fill none, some or all of the argument registers (including a named `long long` and a named struct); a `va_list` started in one compiler's code and read in the other's; `va_copy` | **pass [emulator]**: 211 of 211 reports identical at `-O0`, `-O1`, `-O2`, `-Os` |
| 6 | C++ that needs a runtime (`exec/rung6.cpp`, linked with `exec/cxxrt.c`): 89 events reported in order. Global objects constructed before `main` and destroyed after it in reverse, an array of objects, a global that owns heap memory until exit, template and inline statics, local statics (one first reached from a global constructor), `new`/`delete` through a base with a virtual destructor, `new[]`/`delete[]` with destructors, placement `new`, calls and a deleting destructor through a second base (thunks), a virtual base, pointers to member functions and data, a vector over raw storage, an owning pointer, a type-erased callable holding lambdas, and the count of live heap blocks at each stage and after the last destructor | **pass [emulator]**: 89 of 89 reports identical to a host build's at `-O0`, `-O1`, `-O2`, `-Os` |
| driver | Rung 1 again with the Clang driver doing every step and no flag beyond `--target=metag` and where the GNU tools are (`-B`): `clang -c` runs the assembler, `clang … -o` runs the linker | **pass [emulator]**: 52 of 52 reports identical at `-O0`, `-O1`, `-O2`, `-Os` |
| slots | Where each argument word goes (`exec/slots/`): 111 generated signatures, 521 argument words, the six argument registers and 24 stack words recorded at the call and compared with the rule below | **pass [emulator]**: 0 mismatches for gcc and for clang at `-O0`, `-O1`, `-O2`, `-Os` |

Outside the ladder, sixteen more pairs in `exec/extra/` pass **[emulator]**
at all four levels: software floating point through the runtime's routines,
64-bit variable shifts, compares and selects, a dense switch, computed goto,
bit-fields and narrow members, a call to a gcc-built variadic function,
values kept across many calls, bit tricks with division by constants, a
struct copy; and, new in the second round, the four reproducers that used to
be failures (`sv`, `sr`, `sb`, `va`), complex values and an empty struct
passed and returned (`cx`), 130 sizes, alignments, member offsets,
signedness answers and bit-field images (`ly`), small structs nested in
structs and arrays shared between the two compilers (`ns`), and `va_arg` as
an IR instruction (`vi`, where `llc` is given `vi.ll` in place of Clang's
output).

The runner also has a self-check (`--self-check`: both halves built by gcc, at
`-O1` and `-O2`); rungs 1, 2a, 2b, 4, 5 and the sixteen pairs pass it, so the
C tests do not depend on the optimisation level.

### Running it

`llvm/test/CodeGen/Metag/exec/run-exec.sh` takes every tool and address as an
argument (its header lists them): the emulator command, the loader-image tool,
load and stack addresses, the report port, assembler, linker, the reference
compiler, `llc`, `clang`, and the kernels file for rung 2b.

    run-exec.sh --work DIR --llc …/llc --clang …/clang --ref-cc "…/xgcc -B… -mno-minim" \
      --as …/metag-linux-as --ld …/metag-linux-ld --lib1funcs …/lib1funcs.asm \
      --mkldr CMD --load ADDR --stack ADDR --emu "CMD … -ldr" --emu-env "…" \
      --report-port ADDR --kernels FILE.c   0 driver 1 2 kernels 3 4 5 6 slots extra gaps

Text tests: `llvm-lit llvm/test/CodeGen/Metag` (10 of 10 pass). The two Clang
tests and the driver test were checked by running their RUN lines by hand
(`clang -cc1 -triple metag …` into `FileCheck`, `-fsyntax-only -verify`, and
`clang --target=metag -###` into `FileCheck`); all pass. Clang's
own test suite is not configured in this build (`CLANG_INCLUDE_TESTS=OFF`).

`clang --target=metag` needs no further flags since the third round. The
driver now has a toolchain for the target with these defaults:

- plain `char` is unsigned, as in the reference compiler's ABI;
- no frame pointer;
- no integrated assembler: `clang -c` writes assembly and runs
  `metag-linux-as`, looked for in `-B` directories, beside `clang` and on
  `PATH` (if it is missing the error names it);
- linking runs `metag-linux-ld` (or `--ld-path=`) on what the command line
  names and nothing else. There is no platform behind the target, so start-up
  code, a linker script or section addresses, and the runtime routines are
  the program's to give;
- C++ is compiled with `-fno-exceptions -fno-rtti` unless asked otherwise: a
  `throw` or `try` is a compile error, not a link error. There is no
  unwinder, and no library holding the `type_info` classes that RTTI data
  refers to.

The tests add `-ffreestanding -fno-builtin`, which stay a choice: without
them Clang assumes a hosted C library.

## Failures, each with its smallest source

These are the two pairs in `exec/gaps/` (run them with the rung name `gaps`).

**1. A variable-length array or `alloca`: compile-time fatal error** (`Metag:
variable-sized stack objects are not supported`).

    int vla(int n) { int a[n]; int i, s = 0; for (i = 0; i < n; i++) a[i] = i * i;
      for (i = 0; i < n; i++) s += a[i]; return s; }

**2. Inline assembly with a register constraint: compile error** (`could not
allocate output register for constraint 'r'`). Inline assembly without
operands is passed through as text.

    int ia(int a) { int r; __asm__("ADD %0, %1, #5" : "=r"(r) : "r"(a)); return r; }

### Fixed in the second round

The first report listed four more failures. Each reproducer now gives the
reference output at all four levels and has moved to `exec/extra/`:

| Was | Smallest source | Now |
|---|---|---|
| A two-word struct passed by value did not finish | `struct P { int a, b; }; int f(struct P p, int k)` | `extra/sv` passes; rung 4 |
| A two-word struct returned by value did not finish | `struct P g(int x)` | `extra/sr` passes; rung 4 |
| A five-word struct passed by value did not finish | `struct B { int v[5]; }; int h(struct B b, int k)` | `extra/sb` passes; rung 4 |
| Defining a variadic function was a fatal error | `int sum(int n, ...)` | `extra/va` passes; rung 5 |

One more difference was found while measuring and is fixed too: **record
layout**. The reference compiler aligns every struct and union to four bytes
unless it has the `packed` attribute, so these differed:

    struct c { char c; };                  /* gcc: size 4, align 4; clang was 1, 1 */
    struct h { struct { char c[3]; } a; char d; };   /* gcc: d at 4, size 8; clang was 3, 4 */
    struct c arr[5];                       /* gcc: 20 bytes; clang was 5 */

That changed array strides, the offset of a member after a nested small
struct, and (for `struct h`) the number of argument words. `#pragma pack`
packs the members but does not lift the record's alignment (`#pragma pack(1)
struct { char c; int i; }` is 8 bytes, aligned 4, `i` at offset 1); the
`packed` attribute does (5 bytes, aligned 1). An empty struct has size 0 and
alignment 4. Clang now lays records out the same way on this target; `extra/ly`
compares 130 values and `extra/ns` shares such arrays and nested structs
between the compilers.

### Still different from gcc, or not measured

No case measured in this round still differs. What was **not** measured:

- **C++ class types by value.** The reference toolchain here has no C++
  front end, so there is nothing to compare with. Clang passes a class with a
  non-trivial copy constructor or destructor by reference, and applies the
  four-byte record alignment to classes as well (`struct E {}; sizeof(E)` is 4
  in C++). Clang-to-clang calls are consistent (rung 3).
- **A struct of more than 40 words by value.** 40 words (`rung4`, `a_w40`,
  `r_w40`) is the largest tried; gcc showed no switch to passing by reference
  up to there.
- **Transparent unions and vector types** (`__attribute__((transparent_union))`,
  `vector_size`) as arguments.
- **`va_arg` of a struct as an IR instruction.** Clang expands `va_arg`
  itself (all of rung 5); the instruction form, which only another front end
  would produce, handles one- and two-word scalars (`extra/vi`) and nothing
  else.
- **Bit-field layout beyond five shapes** (`extra/ly`: mixed widths, a 40-bit
  `long long` field, a zero-width field, a field after a `char`, a signed
  3-bit field) and `extra/bf`.
- **Which integer type** `size_t`, `ptrdiff_t` and `wchar_t` are: sizes and
  signedness agree, the underlying types were not compared (it matters for
  C++ name mangling and format warnings only).

Not failures of the compiler, but limits that were met:

- 64-bit division needs `__udivdi3` and friends, which the test runtime does
  not have (the reference build fails to link in the same way).
- A stack frame larger than 64K is a fatal error by design.
- The array form of `new` needs `operator new[]`, and a class with a virtual
  destructor needs `operator delete` even if nothing is ever deleted (the
  deleting destructor refers to it); both are in `cxxrt.c`.

Not tested at all: nested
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
The table was measured again after the second round (structs, record layout,
variadic functions) and the third (driver defaults, among them no frame
pointer): every total is unchanged.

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

- Calling convention (from what gcc emits): see the next section. The callee
  extends narrow arguments itself, because gcc-built callers do not.
- Compares set the flags pseudo-register and are glued to their branch;
  `select` and stored comparison results are built with a short branch.
- No jump tables: a switch becomes compares and branches.
- Division and remainder, 64-bit multiply and shifts, and all floating point
  are calls to the reference toolchain's runtime routines.
- Constants: `MOV #imm` for −32768…65535, `MOVT` for the high half, `ADD` for
  the low half; symbols as `MOVT #HI(sym)` then `ADD #LO(sym)`.

## Arguments, struct returns and variadic functions: gcc 4.2.4's rules as measured

All of this was established by experiment (`exec/slots/` for arguments,
rungs 4 and 5 and the pairs for the rest), not from one example each.

**Argument slots.** Slots 0 to 5 are D1Ar1, D0Ar2, D1Ar3, D0Ar4, D1Ar5,
D0Ar6. Slot 6 is the word just below the stack pointer at the call (A0StP − 4),
slot 7 the one below that, and so on downwards.

- A value of at most four bytes (scalar, or a struct or union of one word)
  takes the next slot.
- A larger value, scalar or aggregate, takes `n = ceil(size / 4)` slots that
  **end on an even slot**: it starts at slot `a = roundup(next + n, 2) − n`,
  skipping one slot when needed. Its words go in **reverse slot order**: the
  word at the lowest address is in slot `a + n − 1`. So a `long long` first
  argument has its low half in D0Ar2 and its high half in D1Ar1, and
  `struct { int v[3]; }` first has `v[0]` in D0Ar4, `v[1]` in D1Ar3, `v[2]` in
  D0Ar2, with D1Ar1 unused.
- Only the size matters, not the members: `struct { char c[5]; }`, `struct {
  long long l; }`, `_Complex float` and `double` are all placed alike.
- A value may run from the registers onto the stack (`f(int, int, int, int,
  struct { int v[3]; })` has `v[2]` in D0Ar6, `v[1]` at A0StP − 4, `v[0]` at
  A0StP − 8). On the stack the reverse slot order is ordinary memory order.
- An empty struct takes no slot.
- Nothing is passed by reference up to the largest size tried (40 words).

**Returns.** An aggregate or complex value of at most four bytes comes back
in D0Re0, of at most eight in D0Re0 (first word) and D1Re0 (second). Anything
larger is written through a pointer the caller passes in slot 0, ahead of the
other arguments, and the callee returns that pointer in D0Re0.

**Variadic functions.** `va_list` is one pointer. On entry the callee stores
the unnamed register slots just above the stack arguments (slot `k` at entry
A0StP + 4·(5 − k)), so every unnamed word is in one descending run. `va_start`
sets the pointer one word above the first unnamed slot. `va_arg` of a type of
at most four bytes steps the pointer down four; of a larger type, down by the
size rounded up to four and then down to a multiple of eight; the value is
read at the new pointer. Named arguments are placed exactly as in any other
call.

**How it is implemented.** `clang/lib/CodeGen/Targets/Metag.cpp` turns each
aggregate argument into one `i32` or an array `[n x i32]`, returns small ones
as `i32` or `i64` and the rest through `sret`, ignores empty records, and
expands `va_arg` with a `ptrmask`. The backend places every multi-word value
(a split `i64` or an array, which it asks to keep together through
`functionArgumentNeedsConsecutiveRegisters`) with the one rule above, stores
the unnamed register slots in a variadic function's prologue, and lowers
`va_start` and the `va_arg` instruction. Record layout is one clause in
Clang's record layout builder.

## C++: what there is and what there is not

There is no gcc C++ compiler for this core in the reference toolchain, so
C++ results are compared with a host build of the same source (rungs 3 and
6), and there is no existing C++ ABI to match: Clang's ordinary (Itanium)
rules apply, on top of the C rules above. C++ meets gcc-built code only
through `extern "C"`.

**What a program has to link** (all in `exec/cxxrt.c`, 124 lines of C that
either compiler can build; the tests build it with gcc):

| Need | Routine | Supplied by the program |
|---|---|---|
| Constructors of global objects | `__cxxrt_init` walks `.init_array` (the linker's `__init_array_start`/`__init_array_end`); start-up calls it before `main` | start-up code that calls it (`exec/crt0.S` assembled with `CXXRT`) |
| Destructors of globals and local statics | `__cxa_atexit`, `__cxa_finalize`, `__dso_handle`; start-up calls `__cxxrt_fini` after `main` | a table size (64 entries by default) |
| Local statics | `__cxa_guard_acquire`, `__cxa_guard_release`, `__cxa_guard_abort` | on a system with threads, locking versions of these three |
| `new`, `delete`, array and sized forms | `_Znwj`, `_Znaj`, `_ZdlPv`, `_ZdaPv`, `_ZdlPvj`, `_ZdaPvj` | `malloc`, `free`, `abort` |
| A call to a pure virtual function | `__cxa_pure_virtual` | `abort` |

Because destructors are registered with `__cxa_atexit` and a module handle
(`__dso_handle`), a loader can run one module's destructors when it unloads
it by calling `__cxa_finalize` with that module's handle. That use was not
tested: every test is one image.

**Not there.**

- **A standard library.** No `<vector>`, `<string>`, `<memory>`, `<new>` or
  `<utility>`; only Clang's own C headers (`<stdint.h>`, `<stddef.h>`,
  `<stdarg.h>` and the like). Rung 6 declares placement `new` itself.
- **Exceptions and RTTI**, hence `dynamic_cast` and `typeid`. Both are off by
  default and nothing was tested with them on.
- **Thread-safe local statics.** The compiled code calls the guard routines,
  but the ones in `cxxrt.c` are for a single thread.
- **Over-aligned `new`** (`operator new(size_t, std::align_val_t)`) and
  **thread-local storage**.

**Not exercised.** `__cxa_pure_virtual`, `__cxa_guard_abort`, a full
`__cxa_atexit` table, an out-of-memory `new`, and `__cxa_finalize` for one
module: a host build cannot be the reference for these.

## What the next rung would need

In the order that would unblock real code soonest:

1. **Wider differential testing.** C++ cannot be cross-checked against gcc,
   so confidence has to come from volume: more C compared with gcc 4.2.4 and
   more C++ compared with a host build, ideally generated programs, before
   any Clang-built code is trusted outside the emulator.
2. **Performance**, in the order the kernel table suggests: flag-setting
   arithmetic and add with carry, post-increment and register-indexed
   addressing, the D1 and address units as allocatable classes (which needs
   a real unit-assignment scheme), hardware loops, and MiniM. C++ can only
   run at this backend's code quality, and leans harder on inlining and
   registers than the C kernels do.
3. **Inline assembly register constraints** (failure 2), which existing
   hand-tuned sources for this core use, and which C++ meets as soon as it
   includes a header that has them.
4. **Variable-sized stack objects** (failure 1): a frame pointer in A0FrP.
5. **A decision on a library** for C++: none (as now), a small set of
   freestanding headers, or a port of a standard library's freestanding
   part.

gcc 4.2.4 remains the only compiler for anything that ships: this backend has
passed the tests above in an emulator and nothing else.
