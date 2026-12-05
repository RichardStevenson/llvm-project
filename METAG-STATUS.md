# Imagination META backend: status

Measured 2026-12-05 (sixth round the same day). Everything marked **[emulator]** was run in a META core
emulator (a QEMU build with a META 2.1 core model, no network); nothing here
ran on hardware.

## What this is

| | |
|---|---|
| LLVM | 23.1.7, tag `llvmorg-23.1.7` (commit `6532c2154`), shallow clone |
| Branch | `metag/23.1.7`; tags `rung-0` … `rung-6` mark the commit at which each rung first passed, `abi-gcc-4.2.4` the end of the second round, `cxx-runtime` the third, `gcc-corpus` the fourth, `alloca` the fifth, `code-size` the commit this report describes |
| Triple | `metag` (`llc -mtriple=metag`, `clang --target=metag`) |
| Output | assembly text only, for the existing GNU assembler (binutils 2.30 `metag-linux-as`) and linker |
| Build | `-DLLVM_TARGETS_TO_BUILD="" -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=Metag -DLLVM_ENABLE_PROJECTS=clang` |

Size of the new target, in lines:

| Part | Files | Lines |
|---|---:|---:|
| Edits to existing LLVM, Clang and libc++ files (triple, data layout, runtime-library entry, build lists, Clang target table, Clang ABI hook-up, record layout, driver defaults, header search, one libc++ struct) | 18 | 62 added, 4 removed |
| Backend, `llvm/lib/Target/Metag/` (TableGen 553, C++ 3,414, CMake 89) | 37 | 4,056 |
| Clang target, `clang/lib/Basic/Targets/Metag.{h,cpp}` | 2 | 115 |
| Clang ABI description, `clang/lib/CodeGen/Targets/Metag.cpp` | 1 | 148 |
| Clang driver toolchain, `clang/lib/Driver/ToolChains/Metag.{h,cpp}` | 2 | 206 |
| Text tests, `llvm/test/CodeGen/Metag/*.ll` | 15 | 1,281 |
| Clang tests, `clang/test/{CodeGen/metag-abi.c,CodeGen/metag-large-arg.c,Sema/metag-record-layout.c,Driver/metag-toolchain.c}` | 4 | 176 |
| Execution tests and runner, `llvm/test/CodeGen/Metag/exec/` (of which the C++ runtime `cxxrt.c` is 185) | 65 | 4,498 |

The backend covers what was asked and no more: move, add, subtract, logic,
shifts, multiply, compare, conditional and unconditional branch, call and
return, 32/16/8-bit load and store with base plus offset, and 32-bit
constants; and, since the second round, the reference compiler's rules for
structs passed and returned by value, for record layout and for variadic
functions; and, since the third round, driver defaults and what C++ with
global objects, local statics and the heap needs at run time; and, since the
fourth round, inline assembly with operands, `__builtin_return_address(0)`
and `__builtin_frame_address(0)`, and comparisons of vector types (expanded
element by element); and, since the fifth round, `alloca` and variable-length
arrays, for which a function gets a frame pointer; and, since the sixth
round, what was needed to bring code size close to the reference compiler's:
registers saved as 64-bit pairs, flag-setting and conditional instructions
and results made in D1 registers, all three put in by a late pass. There is
no MiniM, hardware loop, DSP form, object-file writer or debug information,
and no work on speed as such.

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
| corpus | gcc 4.2.4's own `gcc.c-torture/execute` programs, read in place from a gcc source tree: each is built by both compilers, linked with a small C library (`exec/corpus/`) and run; a program counts if the gcc build ends with `main` returning 0 | **pass [emulator]** with the known list: of 896 counted programs, 853 pass at `-O0` and 859 at `-O1`, `-O2` and `-Os`; every failure has a named reason (see "gcc's own test programs") |
| slots | Where each argument word goes (`exec/slots/`): 111 generated signatures, 521 argument words, the six argument registers and 24 stack words recorded at the call and compared with the rule below | **pass [emulator]**: 0 mismatches for gcc and for clang at `-O0`, `-O1`, `-O2`, `-Os` |

Outside the ladder, eighteen more pairs in `exec/extra/` pass **[emulator]**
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
output); and, new in the fourth round, inline assembly with register,
immediate and memory operands, in/out operands, named registers and a
clobber list (`ia`, 9 reports); and, new in the fifth round, `alloca` and
variable-length arrays (`al`, 18 reports: two blocks alive together, calls
with stack arguments after an allocation, incoming stack arguments read
after one, an array per loop iteration whose space is given back, recursion,
a variadic function, a struct return, 64-bit elements, a fixed frame of 12 KB
beside the array, and a gcc-built caller and callee that have frame pointers
of their own).

The runner also has a self-check (`--self-check`: both halves built by gcc, at
`-O1` and `-O2`); rungs 1, 2a, 2b, 4, 5 and the eighteen pairs pass it, so the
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

The corpus rung takes the directory and the flags as well:

    run-exec.sh … --corpus …/gcc-4.2.4/gcc/testsuite/gcc.c-torture/execute \
      --corpus-flags "-std=gnu89 -w -fwrapv" \
      --corpus-tst-flags "-Wno-int-conversion -Wno-return-mismatch -Wno-incompatible-pointer-types" \
      --corpus-known exec/corpus/gcc-4.2.4-execute.known --lib1-skip "modsi3|unord" --jobs 3 corpus

Text tests: `llvm-lit llvm/test/CodeGen/Metag` (15 of 15 pass). The three Clang
tests and the driver test were checked by running their RUN lines by hand
(`clang -cc1 -triple metag …` into `FileCheck`, `-fsyntax-only -verify`, and
`clang --target=metag -###` into `FileCheck`); all pass. Clang's
own test suite is not configured in this build (`CLANG_INCLUDE_TESTS=OFF`).

`clang --target=metag` needs no further flags since the third round. The
driver now has a toolchain for the target with these defaults:

- plain `char` is unsigned, as in the reference compiler's ABI;
- no frame pointer (the option is about keeping one everywhere; a function
  with `alloca` or a variable-length array has one regardless);
- no integrated assembler: `clang -c` writes assembly and runs
  `metag-linux-as`, looked for in `-B` directories, beside `clang` and on
  `PATH` (if it is missing the error names it);
- linking runs `metag-linux-ld` (or `--ld-path=`) on what the command line
  names and nothing else. There is no platform behind the target, so start-up
  code, a linker script or section addresses, and the runtime routines are
  the program's to give;
- the build machine's include directories are never searched (before the
  fourth round `/usr/include` was, silently). Clang's own headers are;
  `--sysroot=DIR` adds `DIR/include` and, for C++, `DIR/include/c++/v1`;
- C++ is compiled with `-fno-exceptions -fno-rtti` unless asked otherwise: a
  `throw` or `try` is a compile error, not a link error. There is no
  unwinder, and no library holding the `type_info` classes that RTTI data
  refers to.

The tests add `-ffreestanding -fno-builtin`, which stay a choice: without
them Clang assumes a hosted C library.

## Failures, each with its smallest source

`exec/gaps/` (rung name `gaps`) is where a failing pair is kept; there is
none at present. What is left are two limits of the backend that the corpus
met.

**1. A stack frame of more than 64K: compile-time fatal error**, by design
(7 corpus programs, 5 of them only at `-O0`).

**2. An argument of more than 4096 bytes passed by value: compile error**
(3 corpus programs). gcc copies such a struct into the argument area; here
Clang's expansion of it into words made the optimiser run out of memory
(several gigabytes for a 256 KB struct), so it is refused until the copy is
done as a block.

### Fixed in the fifth round

**A variable-length array or `alloca` was a compile-time fatal error** (the
old failure 1). `extra/al` now passes at all four levels and in the
self-check, and the four corpus programs that waited on it pass.

    int vla(int n) { int a[n]; int i, s = 0; for (i = 0; i < n; i++) a[i] = i * i;
      for (i = 0; i < n; i++) s += a[i]; return s; }

How it is done is under "The upward-growing stack" below.

### Fixed in the fourth round

| Was | Smallest source | Now |
|---|---|---|
| Inline assembly with a register constraint was a compile error (the old failure 2) | `__asm__("ADD %0, %1, #5" : "=r"(r) : "r"(a));` | `extra/ia` passes: `r`, `i`, `m`, in/out operands, `{D0.5}`-style named registers, clobbers |
| `__builtin_return_address(0)` and `__builtin_frame_address(0)` stopped the compiler | `void *f(void) { return __builtin_return_address(0); }` | compile and run (`return-address.ll`); a depth other than 0 gives 0 |
| A comparison of vector types stopped the compiler | `typedef int v4 __attribute__((vector_size(16))); v4 f(v4 a, v4 b) { return a < b; }` | expanded element by element (`vector.ll`) |
| Clang ran out of memory on a very large struct by value | `struct S { char c[262144]; }; void g(struct S); void f(struct S *p) { g(*p); }` | a compile error (failure 2) |
| `__attribute__((aligned))` without a value meant 16 bytes | `struct A { char c; int x __attribute__((aligned)); };` | 8, as in gcc: same layout |
| A comparison against a NaN gave a wrong answer | `int f(double a, double b) { return a < b; }` with a NaN | the compiler was right: the reference library's `__unordsf2` and `__unorddf2` are stubs that return without a result, and gcc's own code never calls them. The test runtime has real ones (`exec/support.c`) |
| `_BitInt` was refused | `unsigned _BitInt(128) x;` | accepted (libc++ headers use it) |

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
- **A struct of more than 40 words by value against gcc, word for word.**
  40 words (`rung4`, `a_w40`, `r_w40`) is the largest compared slot by slot;
  the corpus has larger ones that pass within one compiler, and anything over
  4096 bytes is refused (failure 2).
- **Transparent unions and vector types** (`__attribute__((transparent_union))`,
  `vector_size`) as arguments between the two compilers.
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

Not tested at all: anything with exceptions or RTTI, MiniM interworking,
thread-local storage, position-independent code.

## gcc's own test programs

**[emulator]** The corpus rung on the `gcc.c-torture/execute` directory of a
gcc 4.2.4 source tree (943 programs) and its `ieee` directory (50). Each
program checks itself and calls `abort` on a wrong result. Both compilers get
`-std=gnu89 -w -fwrapv`; clang also gets three `-Wno-…` flags for things
that have become errors since these programs were written (an integer where
a pointer is wanted, `return;` in a function with a result, a pointer to an
array where a pointer to its element is wanted).

| | `-O0` | `-O1` | `-O2` | `-Os` |
|---|---:|---:|---:|---:|
| `execute`: counted (the gcc build ends with 0) | 896 | 896 | 896 | 896 |
| pass | 853 | 859 | 859 | 859 |
| fail, all on the known list | 43 | 37 | 37 | 37 |
| `execute/ieee`: counted | 39 | 39 | 39 | 39 |
| pass | 37 | 39 | 39 | 39 |
| fail, all on the known list | 2 | 0 | 0 | 0 |

Not counted, because the gcc build itself does not get to 0 in this harness:
47 of `execute` (28 do not link against the small C library,
11 give another result, 8 do not compile with these flags)
and 11 of `ieee`.

The failures by reason (`exec/corpus/gcc-4.2.4-execute.known` has the names):

| Reason | Programs |
|---|---:|
| A nested function: Clang does not accept the extension | 23 |
| **Backend:** a stack frame of more than 64K (5 only at `-O0`) | 7 |
| A variable-length array inside a struct: Clang does not accept the extension | 4 |
| **Backend:** an argument of more than 4096 bytes by value | 3 |
| `__builtin_setjmp`/`__builtin_longjmp`: not supported for the target | 1 |
| An array whose element size is not a multiple of its alignment: Clang rejects the type | 1 |
| Arithmetic on a bit-field wider than `int`: gcc computes in the field's width, Clang in `unsigned long long` | 1 |
| The program expects undefined or optimiser-dependent behaviour (label addresses in two inlined copies; an out-of-range float conversion at `-O0`; dead code that `-O0` keeps, 2) | 4 |
| **Test runtime:** complex division (`__divsc3`) and infinity arithmetic in the reference soft-float library (gcc at `-O0` fails that one too) | 2 |

No program gives a wrong result that is not explained by one of these. What
the first pass turned up, beyond the fixes in the table above:

- **Signed overflow.** Eight programs pass only with `-fwrapv`: they rely on
  signed arithmetic wrapping, which gcc 4.2.4 does not exploit and Clang
  does. Code written for gcc 4.2.4 should be built with `-fwrapv` under
  Clang until it has been checked.
- **The NaN comparison routines** above: any runtime that goes with
  Clang-built floating-point code needs real `__unordsf2` and `__unorddf2`.
- **Start-up placement.** The linker's default layout puts `.text.unlikely`
  ahead of `.text`, so a cold function can land in front of start-up code in
  an image that is entered at its first byte. The runner now refuses such an
  image; a real program needs a linker script that places start-up first.

## An existing code base through Clang

A firmware code base written for gcc 4.2.4 on this core (read in place, not
part of this repository) was compiled file by file with both compilers, each
file at the optimisation level its own build uses, compile only. Of 184 C
files for the target, gcc itself accepts 141 standing alone with the flags
tried (the rest are host tests or need more definitions).

| | Files |
|---|---:|
| gcc accepts | 141 |
| Clang accepts | 138 (128 before inline-assembly operands) |
| Clang rejects: a gcc builtin of this port (`__builtin_dcache_flush`) | 1 |
| Clang rejects: implicit function declarations (accepted with `-std=gnu89`) | 2 |

The cache-flush instruction the builtin stands for can be written as inline
assembly (`"DCACHE [%0],%1"`), which this compiler assembles to the same
instruction.

Code size has its own section, next. None of this code was run.

## Code size against gcc 4.2.4

`.text` over the 138 files both compilers accept. gcc is at each file's own
level throughout (`-O1` for nearly all, `-O2` or `-O3` for a few) and comes
to 539,044 bytes. Clang's bytes, and the ratio to gcc's:

| Clang at | fifth round | registers saved as pairs | and symbol offsets | and the late rewrites (now) |
|---|---:|---:|---:|---:|
| each file's own level | 864,768 (1.60) | 849,716 (1.58) | | 811,060 (1.50) |
| `-Os` | 644,128 (1.19) | 627,592 (1.16) | | 594,616 (1.10) |
| `-Oz` | 596,420 (1.11) | 578,572 (1.07) | 570,720 (1.06) | **547,048 (1.01)** |

**Both data units (tag `d1-regs`, measured after the table above).** Values
are now allocated in D0 and D1 (register class `DR`, fifteen registers);
only the forms whose operands must share a unit keep D0 (a shift by a
register, `XSDB`/`XSDW`), and the unit rules are checked by the verifier
and before each instruction is printed. Over the same 138 files `.text` at
`-Oz` is 512,940 bytes (0.95 of gcc) and at `-Os` 559,568 (1.04); `SETD`
11,925 → 9,340 and `GETD` 13,730 → 9,990 at `-Oz` (gcc 8,493 and 10,596).
Kernel instructions against gcc `-O2` (25,924,000): 1.12 at `-O1` and
`-O2`, 1.11 at `-Os` (were 1.14, 1.14, 1.13); the gate's counts are
unchanged (ladder 28/28, corpus 853/859/859/859, ieee 37/39/39/39,
self-check 24/24, text tests 18/18). Execution of mixed-unit forms is
proven only through these emulator runs, not on the core.

Two findings.

**The level matters more than the backend did.** Most of the 1.60 measured
in the fourth round was Clang's `-O1` doing more than gcc 4.2.4's `-O1`
(inlining and duplicated code): the same compiler, unchanged, gave 1.19 at
`-Os` and 1.11 at `-Oz`. Code that has to fit should be built by Clang at
`-Oz` or `-Os`, whatever level gcc builds it at. The price in speed, on the
kernels: `-Oz` executes 8 % more instructions than `-O2` (31,939,000 against
29,570,000) for 5 % less code (4,028 bytes against 4,224).

**With four changes the backend is within 2 % of gcc at `-Oz`** (1.01), where
it was 11 % larger:

1. *Callee-saved registers as pairs.* The reference compiler pushes D0.n
   with D1.n as one 64-bit store, several pairs with one `MSETL`, and loads
   them back the same way. This backend now does the same (see "The
   upward-growing stack"); before, it saved each register with its own
   `SETD`.
2. *A symbol plus an offset stays an addition.* `&obj.field` used to become
   one relocated constant per field, two instructions each. The address of
   `obj` is now one value that the fields are reached from by the offset in
   the load or store, so accesses to one object share a register.
3. *Flags from the operation itself.* A late pass
   (`MetagPeephole.cpp`, run on the finished code of each function) turns an
   operation whose result is compared with zero, when only "equal" or "not
   equal" is asked, into its flag-setting form (`ANDS`, `SUBS`, …), and an
   AND made only for the test into `TST`.
4. *Conditional instructions, and values made where they are wanted.* The
   same pass turns a branch around one register copy into a conditional
   `MOV`, and around one constant load into a conditional `ADD` or `SUB`
   when the register holds a constant at most 255 away (a truth value is
   `MOV #1` and `SUBcc #1`). And a value made in a D0 register only to be
   copied into a D1 argument register is made there: constants, addresses
   of symbols and locals, and loads, which all exist with a D1 destination.

Per file at `-Oz`, over the 116 files of more than 500 bytes: the ratio
runs from 0.60 to 1.42 with a median of 1.04, and Clang is smaller in 34
files. LLVM's machine-code verifier (`-verify-machineinstrs`) passes on all
138 files at `-Os` with every change in.

What is left, from counting instructions in the two compilers' assembly at
`-Oz` (gcc 134,761, Clang 136,762, ratio 1.01):

- Clang has 3,432 more `SETD` and 3,134 more `GETD`: values kept on
  the stack, because eight registers are allocated where gcc uses both data
  units. This is the largest remaining difference and needs the D1 unit as
  an allocatable class.
- gcc uses forms this backend does not have: 64-bit `GETL`/`SETL` for data
  as well as for saved registers (2,919 `GETL` in all against 1,036), `MIN`
  and `MAX` (226 and 170), the hardware loop (770 `BR`), and conditional
  forms of more operations.
- Clang's code has 2,024 fewer `CALLR` and 254 fewer returns.

At `-Os` and at the files' own levels most of the remaining difference is
what the optimiser chooses to do, not how the backend writes it.

The whole gate was run with every change in: the ladder, the corpus (every
count as before), the self-check and the text tests. In that run the
gcc-built reference image of rung 1 ran into the time limit at `-O1` and
`-O2`, while all four levels were starting at once; rung 1 passes at both
levels when run again on its own.

## Rung-2 kernels against gcc 4.2.4

**[emulator]** Instruction counts come from the emulator's deterministic mode,
in which the core's timer advances by one microsecond per 1,000 instructions
executed; the harness checks this on every run with a calibration loop of
known length (3,000,001 and 12,000,001 instructions, both read back as exactly
1,000 instructions a tick, in both images). Counts are therefore rounded to
1,000, which is coarse for the shortest kernels. Each count includes the same
gcc-built driver around the kernel. Bytes are the size of each function.
The table is as measured in the sixth round; before it the totals had not
moved since the first (1.20 at every level above `-O0`).

| id | kernel | checksum (both) | gcc -O2 instr | clang -O2 instr | ratio | gcc -O1 instr | clang -Os instr | gcc -O2 bytes | clang -O2 bytes | clang -Os bytes |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | `k_empty` | 2eab2616 | 1,000,000 | 1,200,000 | 1.20 | 1,000,000 | 1,200,000 | 56 | 48 | 48 |
| 1 | `k_mul32` | 24684761 | 800,000 | 2,200,000 | 2.75 | 800,000 | 1,800,000 | 56 | 116 | 100 |
| 2 | `k_mul64` | b8e887bc | 1,160,000 | 1,220,000 | 1.05 | 1,160,000 | 1,220,000 | 132 | 112 | 112 |
| 3 | `k_mulhi` | 7f381e39 | 1,200,000 | 1,150,000 | 0.96 | 1,150,000 | 1,150,000 | 168 | 172 | 172 |
| 4 | `k_div` | b5c36271 | 3,458,000 | 3,478,000 | 1.01 | 3,438,000 | 3,478,000 | 144 | 108 | 108 |
| 5 | `k_div10` | 70c5dc05 | 4,039,000 | 4,019,000 | 1.00 | 4,039,000 | 4,019,000 | 120 | 76 | 76 |
| 6 | `k_shift` | 00000000 | 2,000,000 | 1,800,000 | 0.90 | 2,200,000 | 1,800,000 | 88 | 64 | 64 |
| 7 | `k_add64` | eaf9c421 | 1,300,000 | 1,600,000 | 1.23 | 1,100,000 | 1,600,000 | 92 | 120 | 108 |
| 8 | `k_branch` | f0a247c2 | 1,400,000 | 1,500,000 | 1.07 | 1,200,000 | 1,501,000 | 52 | 96 | 88 |
| 9 | `k_call` | 00051540 | 900,000 | 900,000 | 1.00 | 900,000 | 900,000 | 64 | 60 | 60 |
| 10 | `k_ldb` | 018de586 | 820,000 | 1,025,000 | 1.25 | 820,000 | 1,024,000 | 72 | 84 | 80 |
| 11 | `k_stb` | 000000ff | 1,229,000 | 1,433,000 | 1.17 | 1,025,000 | 1,434,000 | 88 | 96 | 96 |
| 12 | `k_ldw` | 0d0d9000 | 616,000 | 1,024,000 | 1.66 | 615,000 | 1,025,000 | 68 | 84 | 80 |
| 13 | `k_stw` | 000007ff | 615,000 | 1,435,000 | 2.33 | 616,000 | 1,434,000 | 80 | 104 | 104 |
| 14 | `k_memcpy` | 965c8068 | 48,000 | 56,000 | 1.17 | 48,000 | 56,000 | 44 | 48 | 48 |
| 15 | `k_memset` | 26471e03 | 22,000 | 36,000 | 1.64 | 22,000 | 36,000 | 48 | 40 | 40 |
| 16 | `k_copyw` | 61750d77 | 14,000 | 15,000 | 1.07 | 14,000 | 15,000 | 100 | 116 | 116 |
| 17 | `k_setw` | fbf2252d | 12,000 | 12,000 | 1.00 | 11,000 | 12,000 | 76 | 76 | 76 |
| 18 | `k_fadd` | 447a3e7d | 243,000 | 246,000 | 1.01 | 244,000 | 255,000 | 104 | 88 | 92 |
| 19 | `k_fmul` | 41958f72 | 205,000 | 198,000 | 0.97 | 204,000 | 208,000 | 124 | 104 | 108 |
| 20 | `k_fdiv` | 3ec0e9b7 | 200,000 | 198,000 | 0.99 | 200,000 | 201,000 | 124 | 104 | 108 |
| 21 | `k_dadd` | 15d188df | 224,000 | 239,000 | 1.07 | 225,000 | 247,000 | 132 | 152 | 144 |
| 22 | `k_dmul` | 33450400 | 210,000 | 210,000 | 1.00 | 209,000 | 212,000 | 164 | 188 | 180 |
| 23 | `k_mac` | ae41398c | 512,000 | 532,000 | 1.04 | 512,000 | 533,000 | 180 | 204 | 196 |
| 24 | `k_fir` | 02f227d8 | 453,000 | 511,000 | 1.13 | 455,000 | 510,000 | 148 | 196 | 188 |
| 25 | `k_fill565` | d37fc000 | 9,000 | 12,000 | 1.33 | 8,000 | 16,000 | 36 | 36 | 36 |
| 26 | `k_blit565` | 7ff5a200 | 10,000 | 17,000 | 1.70 | 10,000 | 21,000 | 32 | 44 | 44 |
| 27 | `k_crc32` | 5373c85b | 81,000 | 92,000 | 1.14 | 89,000 | 105,000 | 168 | 164 | 188 |
| 28 | `k_mix` | fff82f2f | 32,000 | 36,000 | 1.12 | 23,000 | 38,000 | 108 | 112 | 108 |
| 29 | `k_sha256` | c481b26b | 582,000 | 632,000 | 1.09 | 563,000 | 648,000 | 716 | 848 | 808 |
| 30 | `k_mix2` | fff82f2f | 23,000 | 37,000 | 1.61 | 22,000 | 38,000 | 72 | 112 | 108 |
| 31 | `k_fill565u` | c19f781f | 7,000 | 7,000 | 1.00 | 7,000 | 7,000 | 100 | 92 | 92 |
| 32 | `k_div10m` | a0bb1418 | 2,500,000 | 2,500,000 | 1.00 | 2,500,000 | 2,500,000 | 144 | 148 | 148 |
| | **all** | | 25,924,000 | 29,570,000 | 1.14 | 25,429,000 | 29,243,000 | 3900 | 4212 | 4124 |

Totals for every pairing (instructions executed; `.text` bytes of the kernels
object):

| | clang `-O0` | clang `-O1` | clang `-O2` | clang `-Os` |
|---|---:|---:|---:|---:|
| instructions, against gcc `-O2` (25,924,000) | 58,452,000 (2.25) | 29,592,000 (1.14) | 29,570,000 (1.14) | 29,243,000 (1.13) |
| instructions, against gcc `-O1` (25,429,000) | 58,452,000 (2.30) | 29,594,000 (1.16) | 29,572,000 (1.16) | 29,243,000 (1.15) |
| `.text` bytes, against gcc `-O2` (3,912; gcc `-O1` is 3,776) | 6,780 (1.73) | 4,228 (1.08) | 4,224 (1.08) | 4,136 (1.06) |

So at `-O2` this backend's code is 8 % larger and executes 14 % more
instructions than gcc 4.2.4 `-O2` over the 33 kernels, with identical
results (20 % and 20 % before the sixth round, whose changes were made for
size and gave this as well). Clang `-O2` also moves 992 more bytes into
`.rodata` than gcc does (1,280 against 288). The spread is wide: 0.90 to
2.75 a kernel. The worst cases show what the simple design still costs:

- `k_mul32`, `k_ldw`, `k_stw`: gcc uses the hardware loop counter
  (`TXRPT`/`BR`) and post-increment addressing; here loops count and
  compare.
- `k_add64`: no add with carry; a 64-bit add is two adds, a compare and a
  conditional instruction.
- `k_ldb`, `k_blit565`, `k_fill565`, `k_mix2`, `k_memset`: no
  post-increment or register-indexed store forms, and only eight
  allocatable registers.

## How the two awkward parts were handled

### The upward-growing stack

`TargetFrameLowering` is created with `StackGrowsUp`, 8-byte alignment. On
entry A0StP points one past the caller's frame, and the return address is in
D1RtP (nothing is pushed by the call).

- Prologue: the saved registers are pushed, then `ADD A0StP, A0StP, #rest`
  for locals and outgoing arguments; the epilogue undoes both. Leaf
  functions with no stack objects have neither.
- Every local, spill slot and saved register is addressed at a **negative
  offset from A0StP** (`[A0StP+#-n]`). There is no frame pointer, except in
  a function that allocates at run time (below).
- Incoming stack arguments are fixed objects below the entry stack pointer:
  the seventh argument word is at entry A0StP − 4, the eighth at − 8, and so
  on. Outgoing ones are written to the same places at the top of the caller's
  frame, which is reserved in the prologue (no stack adjustment around calls).
- Callee-saved registers (D0.5 to D0.7, and D1RtP in any function that
  makes a call) are saved as 64-bit pairs, the way the reference compiler
  does it since both halves of a pair cost one instruction: D0.n goes with
  D1.n, and D1RtP is the D1 half of D0FrT. One pair is
  `SETL [A0StP++], D0FrT, D1RtP`; several are one
  `MSETL [A0StP++], D0FrT, D0.5, …`. On return each pair comes back with
  `GETL D0.n, D1.n, [--A0StP]`, or all of them with one `MGETL` through
  A0.2 when that is shorter (four pairs, or three under locals that have to
  be dropped anyway). A function with a frame pointer, and a variadic
  definition (whose register-argument area lies above the entry stack
  pointer), keep the older form: `SETD`/`GETD` for each register at a fixed
  offset.
- Offsets the load and store forms cannot reach, and addresses of far locals,
  go through A0.2, which is reserved as a scratch register:
  `MOV A0.2, A0StP; SUB A0.2, A0.2, #n; GETD Dx, [A0.2]`.
- The address of a local is `SUB Dx, A0StP, #n` (or `MOV` plus `SUB` when `n`
  is above 255).

Checked by rung 2a in both call directions, including a 10,000-byte frame,
recursion, ten-argument calls and callbacks.

**Allocations of run-time size (fifth round).** A function with `alloca`
or a variable-length array, and only such a function, gets a frame pointer:

- On entry it raises A0StP by the fixed frame, stores the caller's A0FrP in a
  slot of that frame and sets A0FrP to the entry value of A0StP. Everything
  in the fixed frame, and the incoming stack arguments below it, is
  addressed from A0FrP. A0FrP is callee-saved in the reference compiler's
  code too.
- An allocation hands out the space from the present A0StP upwards and then
  moves A0StP past it (size rounded to 8; a block that wants more alignment
  than 8 starts at the next such boundary). The block is not touched until
  A0StP has moved, so the rule that nothing live is at or above A0StP holds.
  The reference compiler allocates the same way.
- Such a function reserves no outgoing-argument area. A call with stack
  arguments raises A0StP by their size, stores them as the topmost words
  and lowers A0StP after the call, so the arguments are where the callee
  expects them whatever has been allocated.
- `llvm.stacksave` and `llvm.stackrestore` (a variable-length array in a
  loop or an inner block) copy A0StP out and back.
- On return it sets A0StP from A0FrP, reloads the caller's A0FrP and drops
  the fixed frame.

Not exercised: the scratch-register path for a frame-pointer slot more than
8 KB below the top of the fixed frame (the slot is created last, so it has
always been the topmost word in what was compiled).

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

The cost is half the data registers unused, no use of the address units'
adders, and a `MOV` at each D1 argument that the late pass cannot remove
(it removes the ones whose value is a constant, an address or a load made
for that argument alone); the benefit is that there is no unit-assignment
pass to get wrong. The kernel figures above are with this scheme.

### Other choices worth knowing

- Calling convention (from what gcc emits): see the next section. The callee
  extends narrow arguments itself, because gcc-built callers do not.
- Compares set the flags pseudo-register and are glued to their branch;
  `select` and stored comparison results are built with a short branch,
  which the late pass then replaces with a conditional instruction where
  one fits. The plain operations do not touch the flags on this core, which
  is what lets that pass move flag-setting to an earlier instruction.
- No jump tables: a switch becomes compares and branches.
- Division and remainder, 64-bit multiply and shifts, and all floating point
  are calls to the reference toolchain's runtime routines.
- Constants: `MOV #imm` for −32768…65535, `MOVT` for the high half, `ADD` for
  the low half; symbols as `MOVT #HI(sym)` then `ADD #LO(sym)`. A constant
  offset from a symbol is not folded into the relocation (sixth round).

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

**What a program has to link** (all in `exec/cxxrt.c`, 185 lines of C that
either compiler can build; the tests build it with gcc):

| Need | Routine | Supplied by the program |
|---|---|---|
| Constructors of global objects | `__cxxrt_init` walks `.init_array` (the linker's `__init_array_start`/`__init_array_end`); start-up calls it before `main` | start-up code that calls it (`exec/crt0.S` assembled with `CXXRT`) |
| Destructors of globals and local statics | `__cxa_atexit`, `__cxa_finalize`, `__dso_handle`; start-up calls `__cxxrt_fini` after `main` | a table size (64 entries by default) |
| Local statics | `__cxa_guard_acquire`, `__cxa_guard_release`, `__cxa_guard_abort` | on a system with threads, locking versions of these three |
| `new`, `delete`, array and sized forms; since the fourth round the `nothrow` and aligned forms too | `_Znwj`, `_Znaj`, `_ZdlPv`, `_ZdaPv`, `_ZdlPvj`, `_ZdaPvj`, `_ZnwjRKSt9nothrow_t`, `_ZnwjSt11align_val_t` and their array and delete forms | `malloc`, `free`, `abort` |
| A call to a pure virtual function | `__cxa_pure_virtual` | `abort` |

Because destructors are registered with `__cxa_atexit` and a module handle
(`__dso_handle`), a loader can run one module's destructors when it unloads
it by calling `__cxa_finalize` with that module's handle. That use was not
tested: every test is one image.

**Not there.**

- **A standard library as part of this repository's tests.** A trial with
  this tree's libc++ passed (next section) but is not a rung: it needs a C
  library underneath, and only a handful of functions was written for it.
- **Exceptions and RTTI**, hence `dynamic_cast` and `typeid`. Both are off by
  default and nothing was tested with them on.
- **Thread-safe local statics.** The compiled code calls the guard routines,
  but the ones in `cxxrt.c` are for a single thread.
- **Thread-local storage.**

**Not exercised.** `__cxa_pure_virtual`, `__cxa_guard_abort`, a full
`__cxa_atexit` table, an out-of-memory `new`, and `__cxa_finalize` for one
module: a host build cannot be the reference for these.

### A trial with libc++

**[emulator]** Outside the repository's tests: this tree's libc++ headers,
a hand-written configuration (no threads, no localisation, no wide
characters, no file system, no random device, hardening off), seven of its
source files (`string`, `memory`, `hash`, `algorithm`, `stdexcept`,
`verbose_abort`, `new_helpers`), a few C library functions written for
the trial, `exec/cxxrt.c`, and a linker script that puts start-up first.
`-std=c++20`, no exceptions, no RTTI. Two programs, each compared with a
host build:

| Program | Uses | Reports | `-O0` | `-O1` | `-O2` | `-Os` |
|---|---|---:|---:|---:|---:|---:|
| 1, no heap | `array`, `algorithm`, `bitset`, `numeric`, `optional`, `span`, `string_view`, `tuple`, `variant` | 41 identical at all four levels | 47,996 | 13,520 | 13,194 | 15,140 |
| 2, heap | `vector`, `string`, `to_string`, `stoi`, `unique_ptr`, `shared_ptr`, `weak_ptr`, `map`, `unordered_map`, `function` | 45 identical at all four levels | 101,070 | 44,542 | 44,478 | 42,162 |

The four columns are code plus constants in bytes for the whole image,
measured again in the sixth round (they were 48,900, 14,312, 13,894, 16,092
and 102,650, 47,638, 47,282, 45,506). The split of program 2 measured in the
fourth round, at `-Os`: 24,417 bytes of the program and its template
instantiations, 15,861 of libc++'s own sources, 2,236 of C library, 2,116 of
start-up, division, soft float and `memcpy`, and 888 of `cxxrt.c`.

Two changes in the tree came out of it: the driver no longer searches the
build machine's headers, and the padding inside `basic_string`'s short form
is marked packed, because this target's rule that every struct is aligned to
four bytes otherwise breaks the string layout for `char16_t` and `char32_t`
(a static assertion in `<string>`). `charconv.cpp` does not compile yet (it
wants `<fenv.h>`).

## What the next rung would need

In the order that would unblock real code soonest:

1. **Large objects:** frames over 64K and arguments over 4096 bytes by value
   (failures 1 and 2).
2. **A runtime library for Clang-built code:** NaN comparisons, 64-bit and
   complex division, and whatever else Clang calls that gcc 4.2.4 never did.
3. **The D1 unit as an allocatable class.** It is the largest thing left in
   both size and speed (stack traffic), and the one design decision of the
   first round that the measurements now argue against. It needs a way to
   keep the operands of one operation in one unit.
4. **Speed:** the hardware loop, post-increment and register-indexed
   addressing, add with carry, 64-bit loads and stores, `MIN`/`MAX`, jump
   tables. Size is no longer the reason to do these.
5. **libc++ as a rung**, on a chosen C library, with the configuration and
   linker script kept in the tree.
6. **Generated programs** (random C compared between the two compilers) on
   top of the corpus, and more C++ compared with a host build, since C++
   cannot be cross-checked against gcc.
7. **The port's builtins** that existing sources use (`__builtin_dcache_flush`),
   or a note that inline assembly replaces them.
8. **MiniM** (the 16-bit encoding), if size has to go below the reference
   compiler's 32-bit code.

gcc 4.2.4 remains the only compiler for anything that ships: this backend has
passed the tests above in an emulator and nothing else.
