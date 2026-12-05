#!/bin/bash
# run-exec.sh - run the Metag execution-test ladder in an emulator
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#
# Each rung builds the same source twice, with a reference compiler and with
# the compiler under test, runs both images in an emulator and compares what
# they report.  Nothing here is specific to one emulator or board: every
# tool, address and command-line detail is an argument.
#
# usage: run-exec.sh [options] RUNG...     RUNG = 0 | 1 | 2 | kernels | 3 | 4 | 5 | 6
#        or driver: rung 1 again with the Clang driver doing every step
#        (compile, assemble, link) and no flags beyond the target; needs
#        metag-linux-as and metag-linux-ld beside --as
#        or slots: where each argument word goes, for the signatures in
#        slots/slots.py, checked against the slot rule for both compilers
#        or extra: the pairs in extra/ (NAME.ll beside NAME.c is what llc is
#        given in place of Clang's output for NAME.c), further checks outside the ladder
#        or gaps: the pairs in gaps/, known failures (reported, not
#        counted); the directory exists only while there are some
#        or corpus: every self-checking C program in the directory given
#        with --corpus (main returns 0 or calls exit(0) when all is well and
#        calls abort() otherwise), linked with corpus/libc.c.  A program
#        counts only if it passes when built by the reference compiler
#        or pair=NAME,DRIVER.c,TEST.c: any driver (built by the reference
#        compiler, with main) and test file (built by both), for reproducers
#
#   --work DIR          where to build (required)
#   --llc PATH          llc with the Metag target
#   --clang PATH        clang with the Metag target
#   --opt FLAG          optimisation level for the compiler under test (-O2)
#   --ref-cc "CMD"      reference C compiler; run as CMD FLAGS -S -o OUT.s IN.c
#   --ref-opt FLAG      optimisation level for the reference compiler (-O2)
#   --ref-sed EXPR      sed expression applied to the reference compiler's
#                       assembly before it is assembled (optional)
#   --as PATH, --ld PATH  assembler and linker; objcopy, size and nm are
#                       taken from beside the assembler
#   --lib1funcs PATH    the reference toolchain's lib1funcs.asm (32-bit
#                       division and soft float), built one routine per
#                       object; --lib1-skip REGEX leaves routines out
#                       (those support.c has its own version of: modsi3
#                       and the two unord routines)
#   --rt-objs "FILES"  objects or archives that give every runtime routine
#                       (division, 64-bit shifts, soft float, mem*): used in
#                       place of support.c and lib1funcs; start-up and the
#                       C++ runtime are still built here
#   --mkldr "CMD"       wraps a flat binary for the emulator's loader; run as
#                       CMD IN.bin OUT.ldr LOAD-ADDRESS STACK-ADDRESS
#   --load ADDR         link and load address
#   --stack ADDR        initial stack pointer (the stack grows upwards)
#   --emu "CMD"         emulator command up to the loader file, which is
#                       appended; may start with a wrapper such as a
#                       network-isolating one
#   --emu-env "V=X .."  environment variables for the emulator
#   --report-port ADDR  address of the port the tests report to; the emulator
#                       must log a store to it as
#                       "write <8 hex digits> size=4 value=<8 hex digits>"
#   --kernels PATH      C file of kernels for the "kernels" rung (it is read
#                       in place; see bench_main.c for the interface)
#   --host-cxx PATH     host C++ compiler for rung 3 (g++)
#   --corpus DIR        directory of programs for the "corpus" rung (read in
#                       place)
#   --corpus-flags "F"  flags for both compilers on those programs
#   --corpus-tst-flags "F"  more flags for the compiler under test only
#   --corpus-known FILE lines "NAME LEVELS reason": programs expected to
#                       fail, which are reported but do not fail the rung.
#                       LEVELS is "all" or the --opt values it fails at,
#                       separated by commas
#   --jobs N            programs of the corpus built and run at once (4)
#   --time-limit SEC    host seconds allowed per emulator run (120)
#   --self-check        build the "under test" half with the reference
#                       compiler at -O1 instead: checks the harness and that
#                       the C tests do not depend on the optimisation level
#
# Exit status: 0 if every rung asked for passed.

set -u
here=$(cd "$(dirname "$0")" && pwd)

work= llc= clang= opt=-O2 refcc= refopt=-O2 refsed= as= ld= lib1= lib1skip='^$' rtlib=
mkldr= load= stack= emu= emuenv= port= kernels= hostcxx=g++ limit=120 self=
corpus= corpusflags= corpustst= corpusknown=/dev/null jobs=4
rungs=
while [ $# -gt 0 ]; do
  case $1 in
    --work) work=$2; shift 2 ;;
    --llc) llc=$2; shift 2 ;;
    --clang) clang=$2; shift 2 ;;
    --opt) opt=$2; shift 2 ;;
    --ref-cc) refcc=$2; shift 2 ;;
    --ref-opt) refopt=$2; shift 2 ;;
    --ref-sed) refsed=$2; shift 2 ;;
    --as) as=$2; shift 2 ;;
    --ld) ld=$2; shift 2 ;;
    --lib1funcs) lib1=$2; shift 2 ;;
    --lib1-skip) lib1skip=$2; shift 2 ;;
    --rt-objs) rtlib=$2; shift 2 ;;
    --mkldr) mkldr=$2; shift 2 ;;
    --load) load=$2; shift 2 ;;
    --stack) stack=$2; shift 2 ;;
    --emu) emu=$2; shift 2 ;;
    --emu-env) emuenv=$2; shift 2 ;;
    --report-port) port=$2; shift 2 ;;
    --kernels) kernels=$2; shift 2 ;;
    --host-cxx) hostcxx=$2; shift 2 ;;
    --corpus) corpus=$2; shift 2 ;;
    --corpus-flags) corpusflags=$2; shift 2 ;;
    --corpus-tst-flags) corpustst=$2; shift 2 ;;
    --corpus-known) corpusknown=$2; shift 2 ;;
    --jobs) jobs=$2; shift 2 ;;
    --time-limit) limit=$2; shift 2 ;;
    --self-check) self=1; clang=unused; shift ;;
    -*) echo "unknown option $1" >&2; exit 2 ;;
    *) rungs="$rungs $1"; shift ;;
  esac
done
need() { eval "[ -n \"\${$1}\" ]" || { echo "missing --$2" >&2; exit 2; }; }
need work work; need as as
[ -n "$rungs" ] || { echo "no rung given" >&2; exit 2; }
mkdir -p "$work"
tooldir=$(dirname "$as"); toolpre=$(basename "$as"); toolpre=${toolpre%as}
objcopy=$tooldir/${toolpre}objcopy; size=$tooldir/${toolpre}size
nm=$tooldir/${toolpre}nm

fail=0
say() { printf '%s\n' "$*"; }

# ---- building ---------------------------------------------------------------

# ref_cc OUT.o IN.c [FLAGS]: the reference compiler, through assembly text.
ref_cc() {
  local o=$1 c=$2; shift 2
  $refcc -ffreestanding -fno-builtin -I"$here" -DREPORT_PORT=${port}u "$@" \
    -S -o "${o%.o}.s" "$c" || return 1
  [ -z "$refsed" ] || sed -i "$refsed" "${o%.o}.s"
  "$as" -o "$o" "${o%.o}.s"
}

# tst_cc OUT.o IN.c|IN.cpp [FLAGS]: the compiler under test, likewise.
tst_cc() {
  local o=$1 c=$2; shift 2
  if [ -n "$self" ]; then ref_cc "$o" "$c" -O1; return; fi
  "$clang" --target=metag -ffreestanding -fno-builtin \
    -I"$here" -DREPORT_PORT=${port}u "$@" -S -o "${o%.o}.s" "$c" || return 1
  "$as" -o "$o" "${o%.o}.s"
}

# Objects every image needs, built once with the reference tools.
runtime() {
  local d
  [ -f "$work/rt/done" ] && return 0
  need refcc ref-cc; need ld ld; need port report-port
  mkdir -p "$work/rt"
  "$as" --defsym REPORT_HI=$((port >> 16)) --defsym REPORT_LO=$((port & 0xffff)) \
    -o "$work/rt/crt0.o" "$here/crt0.S" || return 1
  "$as" --defsym REPORT_HI=$((port >> 16)) --defsym REPORT_LO=$((port & 0xffff)) \
    --defsym CXXRT=1 -o "$work/rt/crt0-cxx.o" "$here/crt0.S" || return 1
  ref_cc "$work/rt/cxxrt.o" "$here/cxxrt.c" -O1 || return 1
  ref_cc "$work/rt/support.o" "$here/support.c" -O1 || return 1
  rtobjs="$work/rt/support.o"
  if [ -n "$rtlib" ]; then
    rtobjs="$rtlib"
  elif [ -n "$lib1" ]; then
    for d in $(grep -o '^#ifdef  *L_[a-z0-9_]*' "$lib1" | sed 's/#ifdef  *//' |
               sort -u | grep -v -E "$lib1skip"); do
      $refcc -E -P -x assembler-with-cpp -D$d "$lib1" > "$work/rt/$d.s" || return 1
      "$as" -o "$work/rt/$d.o" "$work/rt/$d.s" || return 1
      rtobjs="$rtobjs $work/rt/$d.o"
    done
  fi
  echo "$rtobjs" > "$work/rt/done"
}

# link_image NAME OBJECTS...: NAME.elf, NAME.bin and NAME.ldr in $work.
link_image() {
  local n=$1; shift
  need mkldr mkldr; need load load; need stack stack
  "$ld" -Ttext "$load" -e _start -o "$work/$n.elf" "${crt0:-$work/rt/crt0.o}" "$@"     $(cat "$work/rt/done") || return 1
  "$objcopy" -O binary "$work/$n.elf" "$work/$n.bin" || return 1
  # The image is entered at its first byte, so start-up has to be there. The
  # linker's default layout puts .text.unlikely ahead of .text.
  [ "$("$nm" "$work/$n.elf" | awk '$3 == "_start" { print $1 }')" = "$(printf '%08x' $((load)))" ] ||
    { echo "$n: _start is not at the load address $load (code placed ahead of start-up)" >&2; return 1; }
  $mkldr "$work/$n.bin" "$work/$n.ldr" "$load" "$stack" > "$work/$n.mkldr.log" || return 1
}

# ---- running ----------------------------------------------------------------

# run_image NAME: runs NAME.ldr until it reports the end marker, then writes
# NAME.out, one "tag value" line per report.
run_image() {
  local n=$1 log="$work/$1.log" i pid
  need emu emu
  rm -f "$log"
  ( exec env $emuenv $emu "$work/$n.ldr" > "$log" 2>&1 ) &
  pid=$!
  local tagport; tagport=$(printf '%08x' $((port)))
  i=$(($(date +%s) + limit))
  while [ "$(date +%s)" -lt $i ]; do
    grep -a -q "write $tagport size=4 value=dead0000" "$log" 2>/dev/null && break
    kill -0 $pid 2>/dev/null || break
    sleep 0.1
  done
  # The emulator may sit below a wrapper: stop the whole group it started.
  pkill -TERM -P $pid 2>/dev/null; kill $pid 2>/dev/null
  sleep 0.2
  pkill -KILL -P $pid 2>/dev/null; kill -KILL $pid 2>/dev/null; wait $pid 2>/dev/null
  pkill -KILL -f "$work/$n.ldr" 2>/dev/null
  python3 - "$log" "$tagport" "$(printf '%08x' $((port + 4)))" > "$work/$n.out" <<'PY'
import re, sys
log = open(sys.argv[1], 'rb').read().decode('latin-1')
tag = None
done = False
for port, value in re.findall(r'write ([0-9a-f]{8}) size=4 value=([0-9a-f]{8})', log):
    if port == sys.argv[2]:
        tag = value
    elif port == sys.argv[3] and tag is not None:
        print(tag, value)
        done = done or tag == 'dead0000'
        tag = None
if not done:
    print('NO-END-MARKER')
PY
  ! grep -q NO-END-MARKER "$work/$n.out"
}

# compare A B WHAT [TAG-REGEX]: the reports of two runs must be identical.
compare() {
  local a="$work/$1.out" b="$work/$2.out" what=$3 pat=${4:-.}
  grep -E "^($pat)" "$a" > "$a.cmp"; grep -E "^($pat)" "$b" > "$b.cmp"
  local n; n=$(wc -l < "$a.cmp")
  if [ "$n" -gt 0 ] && cmp -s "$a.cmp" "$b.cmp"; then
    say "PASS $what: $n reports identical"
  else
    say "FAIL $what"; diff "$a.cmp" "$b.cmp" | head -20; fail=1
  fi
}

# ---- rungs ------------------------------------------------------------------

rung0() {
  need llc llc
  printf 'define void @empty() {\n  ret void\n}\n' > "$work/empty.ll"
  if "$llc" -mtriple=metag -o "$work/empty.s" "$work/empty.ll" &&
     "$as" -o "$work/empty.o" "$work/empty.s" &&
     "$nm" "$work/empty.o" | grep -q " T _empty$"; then
    say "PASS rung 0: llc output for an empty function assembles"
  else
    say "FAIL rung 0"; fail=1
  fi
}

# pair NAME DRIVER.c TEST.c: one image with TEST built by each compiler.
pair() {
  local n=$1 drv=$2 tst=$3
  runtime || return 1
  ref_cc "$work/$n-main.o" "$drv" $refopt || return 1
  ref_cc "$work/$n-ref.o" "$tst" $refopt || return 1
  if [ -z "$self" ] && [ -f "${tst%.c}.ll" ]; then
    # The same function written as IR, for what Clang never emits.
    "$llc" -mtriple=metag ${opt/#-O[12sz]/-O2} -o "$work/$n-tst.s" "${tst%.c}.ll" &&
      "$as" -o "$work/$n-tst.o" "$work/$n-tst.s" || return 1
  else
    tst_cc "$work/$n-tst.o" "$tst" $opt || return 1
  fi
  link_image "$n-ref" "$work/$n-main.o" "$work/$n-ref.o" || return 1
  link_image "$n-tst" "$work/$n-main.o" "$work/$n-tst.o" || return 1
  run_image "$n-ref" || { say "reference image did not finish"; return 1; }
  run_image "$n-tst" || { say "image under test did not finish"; return 1; }
}

rung1() {
  need clang clang
  pair rung1 "$here/rung1_main.c" "$here/rung1_leaf.c" || { say "FAIL rung 1"; fail=1; return; }
  compare rung1-ref rung1-tst "rung 1 (leaf integer functions)"
}

rung2() {
  need clang clang
  pair rung2 "$here/rung2_main.c" "$here/rung2_mem.c" || { say "FAIL rung 2"; fail=1; return; }
  compare rung2-ref rung2-tst "rung 2 (loads, stores, frames, calls both ways)"
}

rung4() {
  need clang clang
  pair rung4 "$here/rung4_main.c" "$here/rung4_struct.c" || { say "FAIL rung 4"; fail=1; return; }
  compare rung4-ref rung4-tst "rung 4 (structs by value and returned, both ways)"
}

rung5() {
  need clang clang
  pair rung5 "$here/rung5_main.c" "$here/rung5_varargs.c" || { say "FAIL rung 5"; fail=1; return; }
  compare rung5-ref rung5-tst "rung 5 (variadic functions and va_list, both ways)"
}

rung_slots() {
  need clang clang
  python3 "$here/slots/slots.py" gen "$work/slots_calls.c" &&
    pair slots "$here/slots/slots_main.c" "$work/slots_calls.c" ||
    { say "FAIL slots"; fail=1; return; }
  local r t
  r=$(python3 "$here/slots/slots.py" check "$work/slots-ref.out") || { say "FAIL slots (reference): $r"; fail=1; return; }
  t=$(python3 "$here/slots/slots.py" check "$work/slots-tst.out") || { say "FAIL slots (under test): $t"; fail=1; return; }
  say "PASS slots: reference $r; under test $t"
}

rung_kernels() {
  need clang clang; need kernels kernels
  pair kern "$here/bench_main.c" "$kernels" || { say "FAIL kernels"; fail=1; return; }
  compare kern-ref kern-tst "rung 2 kernels (checksums)" "00003"
  say "code size of the kernels (.text bytes):" \
      "reference $("$size" -A "$work/kern-ref.o" | awk '$1==".text"{print $2}')," \
      "under test $("$size" -A "$work/kern-tst.o" | awk '$1==".text"{print $2}')"
  python3 - "$work/kern-ref.out" "$work/kern-tst.out" <<'PY'
import sys
def load(path):
    return {int(t, 16): int(v, 16) for t, v in (l.split() for l in open(path) if ' ' in l)}
ref, tst = load(sys.argv[1]), load(sys.argv[2])
# spin(n) runs 3n+1 instructions; the two calibration runs give the size of a tick.
for name, r in (('reference', ref), ('under test', tst)):
    print('%s: tick = %.1f instructions (1M-turn run), %.1f (4M-turn run)'
          % (name, 3000001.0 / r[0x4f01], 12000001.0 / r[0x4f04]))
per_ref, per_tst = 12000001.0 / ref[0x4f04], 12000001.0 / tst[0x4f04]
print('%-4s %-10s %14s %14s %7s' % ('id', 'checksum', 'ref instr', 'test instr', 'ratio'))
tr = tt = 0
for k in sorted(t for t in ref if 0x3000 <= t < 0x4000):
    i = k - 0x3000
    a, b = ref[0x4000 + i] * per_ref, tst.get(0x4000 + i, 0) * per_tst
    tr += a; tt += b
    print('%-4d %08x%s %14.0f %14.0f %7.2f'
          % (i, ref[k], ' ' if tst.get(k) == ref[k] else '!', a, b, b / a if a else 0))
print('%-4s %-10s %14.0f %14.0f %7.2f' % ('all', '', tr, tt, tt / tr))
PY
}

rung3() {
  need clang clang
  runtime || { say "FAIL rung 3"; fail=1; return; }
  if tst_cc "$work/rung3-tst.o" "$here/rung3.cpp" --driver-mode=g++ -std=c++17 $opt &&
     link_image rung3-tst "$work/rung3-tst.o" && run_image rung3-tst &&
     $hostcxx -std=c++17 -O1 -DHOST_BUILD -I"$here" -o "$work/rung3-host" "$here/rung3.cpp"; then
    "$work/rung3-host" > "$work/rung3-host.out"
    compare rung3-host rung3-tst "rung 3 (freestanding C++17 against a host build)" "00005"
  else
    say "FAIL rung 3"; fail=1
  fi
}

# C++ that needs the runtime in cxxrt.c and the start-up that runs
# constructors and destructors.
rung6() {
  need clang clang
  runtime || { say "FAIL rung 6"; fail=1; return; }
  if tst_cc "$work/rung6-tst.o" "$here/rung6.cpp" --driver-mode=g++ -std=c++17 $opt &&
     crt0="$work/rt/crt0-cxx.o" link_image rung6-tst "$work/rung6-tst.o" "$work/rt/cxxrt.o" &&
     run_image rung6-tst &&
     $hostcxx -std=c++17 -O1 -DHOST_BUILD -I"$here" -o "$work/rung6-host" "$here/rung6.cpp"; then
    "$work/rung6-host" > "$work/rung6-host.out"
    compare rung6-host rung6-tst "rung 6 (C++ with global objects, local statics and the heap, against a host build)" "00008"
  else
    say "FAIL rung 6"; fail=1
  fi
}

# Rung 1's test with nothing but the driver: clang compiles and runs the
# assembler, clang runs the linker, and no flag says how.
rung_driver() {
  need clang clang
  runtime || { say "FAIL driver"; fail=1; return; }
  local b; b=$(dirname "$as")
  if [ ! -x "$b/metag-linux-as" ] || [ ! -x "$b/metag-linux-ld" ]; then
    say "FAIL driver: no metag-linux-as and metag-linux-ld beside $as"; fail=1; return
  fi
  if ref_cc "$work/drv-main.o" "$here/rung1_main.c" $refopt &&
     ref_cc "$work/drv-ref.o" "$here/rung1_leaf.c" $refopt &&
     link_image drv-ref "$work/drv-main.o" "$work/drv-ref.o" && run_image drv-ref &&
     "$clang" --target=metag -B"$b" -ffreestanding -I"$here" -DREPORT_PORT=${port}u $opt \
       -c -o "$work/drv-tst.o" "$here/rung1_leaf.c" &&
     "$clang" --target=metag -B"$b" -Wl,-Ttext,"$load" -e _start -o "$work/drv-tst.elf" \
       "$work/rt/crt0.o" "$work/drv-main.o" "$work/drv-tst.o" $(cat "$work/rt/done") &&
     "$objcopy" -O binary "$work/drv-tst.elf" "$work/drv-tst.bin" &&
     $mkldr "$work/drv-tst.bin" "$work/drv-tst.ldr" "$load" "$stack" > "$work/drv-tst.mkldr.log" &&
     run_image drv-tst; then
    compare drv-ref drv-tst "driver (rung 1 compiled, assembled and linked by clang alone)"
  else
    say "FAIL driver"; fail=1
  fi
}

# each_pair DIR: every NAME.c with a NAME_main.c beside it, as a pair.
each_pair() {
  local d=$1 t n
  need clang clang
  for t in "$here/$d"/*_main.c; do
    n=$(basename "${t%_main.c}")
    if pair "$d-$n" "$t" "$here/$d/$n.c" > "$work/$d-$n.build.log" 2>&1; then
      compare "$d-$n-ref" "$d-$n-tst" "$d/$n"
    else
      say "FAIL $d/$n: $(grep -m1 -E "error|did not finish|undefined" "$work/$d-$n.build.log")"
      fail=1
    fi
  done
}

# corpus_one NAME FILE: one program built by each compiler and run; the
# outcome is one line in corpus/NAME.res.
corpus_one() {
  local n=$1 src=$2 cdir="$work/corpus" r
  local flags="-I$here/corpus/include $corpusflags"
  if ! ref_cc "$cdir/$n-ref.o" "$src" $refopt $flags > "$cdir/$n-ref.build.log" 2>&1; then
    echo "$n skip reference-compile" > "$cdir/$n.res"; return
  fi
  if ! link_image "corpus/$n-ref" "$cdir/$n-ref.o" "$cdir/libc.o" >> "$cdir/$n-ref.build.log" 2>&1; then
    echo "$n skip reference-link" > "$cdir/$n.res"; return
  fi
  run_image "corpus/$n-ref"
  r=$(awk '$1 == "dead0000" { print $2 }' "$cdir/$n-ref.out")
  if [ "$r" != 00000000 ]; then
    echo "$n skip reference-result ${r:-none}" > "$cdir/$n.res"; return
  fi
  # A compiler that does not stop is a failure too: cap its time and memory.
  ( ulimit -t $((limit * 3)) -v 4194304
    tst_cc "$cdir/$n-tst.o" "$src" $opt $flags $corpustst ) > "$cdir/$n-tst.build.log" 2>&1
  r=$?
  if [ $r -ne 0 ]; then
    if grep -q -E 'error' "$cdir/$n-tst.build.log"; then
      echo "$n fail compile: $(grep -m1 -E 'error' "$cdir/$n-tst.build.log" | cut -c1-200)"
    else
      echo "$n fail compile: the compiler did not finish within its limits"
    fi > "$cdir/$n.res"
    return
  fi
  if ! link_image "corpus/$n-tst" "$cdir/$n-tst.o" "$cdir/libc.o" >> "$cdir/$n-tst.build.log" 2>&1; then
    echo "$n fail link: $(grep -m1 -E 'undefined|rror' "$cdir/$n-tst.build.log" | cut -c1-200)" > "$cdir/$n.res"; return
  fi
  run_image "corpus/$n-tst"
  r=$(awk '$1 == "dead0000" { print $2 }' "$cdir/$n-tst.out")
  case $r in
    00000000) echo "$n pass" ;;
    0000ab07) echo "$n fail run: abort() called" ;;
    "") echo "$n fail run: did not finish" ;;
    *) echo "$n fail run: result $r" ;;
  esac > "$cdir/$n.res"
}

rung_corpus() {
  need corpus corpus; need clang clang
  local cdir="$work/corpus" f n running=0
  runtime || { say "FAIL corpus"; fail=1; return; }
  rm -rf "$cdir"; mkdir -p "$cdir"
  ref_cc "$cdir/libc.o" "$here/corpus/libc.c" -O1 ||
    { say "FAIL corpus: the support library does not build"; fail=1; return; }
  for f in "$corpus"/*.c; do
    n=$(basename "${f%.c}")
    corpus_one "$n" "$f" &
    running=$((running + 1))
    if [ $running -ge "$jobs" ]; then wait -n; running=$((running - 1)); fi
  done
  wait
  cat "$cdir"/*.res > "$cdir/results.txt"
  # Split the failures into those the known list names and the rest.
  awk -v opt="$opt" '
       NR == FNR { if ($1 != "" && $1 !~ /^#/ && ($2 == "all" || index("," $2 ",", "," opt ",")))
                     known[$1] = 1
                   next }
       $2 == "fail" { print (($1 in known) ? "KNOWN" : "FAIL") " corpus " $0 }
       $2 == "pass" && ($1 in known) { print "NOTE corpus " $1 " is on the known list but passes" }' \
    "$corpusknown" "$cdir/results.txt" | sed 's/ fail / /' > "$cdir/failures.txt"
  cat "$cdir/failures.txt"
  awk -v what="corpus $corpus" -v known="$(grep -c '^KNOWN' "$cdir/failures.txt")" '
    { n++ }
    $2 == "skip" { skip[$3]++; next }
    $2 == "pass" { pass++; next }
    { bad++ }
    END {
      printf "%s: %d programs, %d counted (the reference build passes), %d pass, %d fail of which %d known\n",
             what, n, pass + bad, pass, bad, known
      for (k in skip) printf "  not counted, %s: %d\n", k, skip[k]
    }' "$cdir/results.txt"
  if grep -q '^FAIL' "$cdir/failures.txt" || ! grep -q ' pass$' "$cdir/results.txt"; then
    fail=1
  else
    say "PASS corpus"
  fi
}

for r in $rungs; do
  case $r in
    corpus) rung_corpus ;;
    0) rung0 ;;
    1) rung1 ;;
    2) rung2 ;;
    kernels) rung_kernels ;;
    3) rung3 ;;
    4) rung4 ;;
    5) rung5 ;;
    6) rung6 ;;
    driver) rung_driver ;;
    slots) rung_slots ;;
    extra) each_pair extra ;;
    gaps) if [ -d "$here/gaps" ]; then keep=$fail; each_pair gaps; fail=$keep
          else say "gaps: there are none at present"; fi ;;
    pair=*)
      IFS=, read -r pn pd pt <<EOF2
${r#pair=}
EOF2
      need clang clang
      if pair "$pn" "$pd" "$pt"; then compare "$pn-ref" "$pn-tst" "pair $pn"
      else say "FAIL pair $pn"; fail=1; fi ;;
    *) echo "unknown rung $r" >&2; exit 2 ;;
  esac
done
exit $fail
