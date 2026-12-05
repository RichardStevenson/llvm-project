#!/usr/bin/env python3
# slots.py - where each argument word goes: generate callers, check a dump
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#
# The measurement behind the argument-slot rule.  "gen" writes C callers that
# pass marked values, one function for each signature below, to a routine
# that records the six argument registers and 24 stack words
# (slots_main.c).  "check" reads the reports of a run and compares every
# argument word with the rule:
#
#   a value of at most four bytes takes the next slot;
#   a larger one takes ceil(size / 4) slots, its words in reverse order,
#   and ends on an even slot.
#
# Slots 0 to 5 are D1Ar1, D0Ar2, D1Ar3, D0Ar4, D1Ar5, D0Ar6; slot 6 is the
# word below the stack pointer at the call, slot 7 the one below that.
#
# usage: slots.py gen OUT.c | slots.py check RUN.out

import sys

# name: (declaration or None, type name, size in bytes)
TYPES = {
    'i': (None, 'int', 4), 'L': (None, 'long long', 8),
    'D': (None, 'double', 8), 'F': (None, 'float', 4),
    'P': (None, 'void *', 4),
}
for n in (1, 2, 3, 4, 5, 6, 7, 8, 12):
    TYPES['W%d' % n] = ('struct W%d { int a[%d]; };' % (n, n),
                        'struct W%d' % n, 4 * n)
for name, body, size in (
        ('C1', 'char c;', 1), ('C3', 'char c[3];', 3), ('C5', 'char c[5];', 5),
        ('C9', 'char c[9];', 9), ('H1', 'short s;', 2), ('H3', 'short s[3];', 6),
        ('CI', 'char c; int i;', 8), ('LL', 'long long l;', 8),
        ('ILL', 'int i; long long l;', 16), ('DD', 'double d;', 8),
        ('FF', 'float f;', 4), ('F2', 'float f[2];', 8),
        ('N3', 'struct W1 a; struct W2 b;', 12),
        ('LL2', 'long long l[2];', 16),
        ('ILLI', 'int i; long long l; int j;', 24),
        ('BF', 'unsigned a : 3; int b : 17; unsigned c : 20;', 8)):
    TYPES[name] = ('struct %s { %s };' % (name, body), 'struct ' + name, size)
TYPES['PK'] = ('struct PK { char c; int i; } __attribute__((packed));',
               'struct PK', 5)
# Every struct that is not packed is aligned to a word, so these are two and
# three words.
TYPES['NC'] = ('struct NC { struct C3 a; char d; };', 'struct NC', 8)
TYPES['AC'] = ('struct AC { struct C1 a[3]; };', 'struct AC', 12)
TYPES['A8'] = ('struct A8 { int i; } __attribute__((aligned(8)));',
               'struct A8', 8)
TYPES['A16'] = ('struct A16 { int i; } __attribute__((aligned(16)));',
                'struct A16', 16)
TYPES['LD'] = (None, 'long double', 8)
TYPES['E0'] = ('struct E0 { };', 'struct E0', 0)
TYPES['CF'] = (None, '_Complex float', 8)
TYPES['CD'] = (None, '_Complex double', 16)
TYPES['CN'] = (None, '_Complex int', 8)
TYPES['CS'] = (None, '_Complex short', 4)
TYPES['U1'] = ('union U1 { int i; char c; };', 'union U1', 4)
TYPES['U2'] = ('union U2 { long long l; char c; };', 'union U2', 8)

SIGS = [s.split() for s in '''
W1|W2|W3|W4|W5|W6|W7|W8|W12|C1|C3|C5|C9|H1|H3|CI|LL|ILL|DD|FF|F2|U1|U2|N3|LL2
ILLI|PK|BF|i W1|i W2|i W3|i W5|W1 i|W2 i|W3 i|W5 i|W6 i|W7 i|W8 i|i W2 i
i W3 i|i i i i i W2|i i i i i W3|i i i i W3|i i i i i i W2|i i i i i i W3
W3 W3|W4 W4|W2 W2 W2 W2|W5 i i|i LL|i ILL|i DD|i L|i D|W1 L|i i i W2 L
i i i i i L|i i i i i LL|i i i i i D|i C5|i C9 i|C1 C1|H3 i|CI i|F i|D i
i F2|i i L|i L i|L L L L|i ILLI|i LL2|i i LL2|i i i LL2|i i i i i LL2|W3 L
W1 W1 W1|i i i i i i L|i i i i i i i L|i PK i|i BF|P W3 P|i U2|i i i i i U2
W1 W3 W1 W3|i W5 W3|W12 i|i W12 i|i i i i i i i W3 i
NC|i NC i|AC i|i AC i|A8|i A8 i|i A16 i|i i i A16|i LD i|i i i i i LD|i E0 i|E0 i|E0 W2|CF|i CF i|i CD i|CN i|i CN|i CS i|i i i i i CF|i i i i i CD
'''.replace('\n', '|').split('|') if s.strip()]

DUMP_WORDS = 30
MARK_WORDS = 8  # words of each argument that carry a mark


def mark(t, k, j):
    return (0xA0000000 | t << 16 | (k + 1) << 8) + j


def gen(path):
    out = ['#include "harness.h"',
           'extern void *volatile spyp;', 'extern void dump(int t);']
    out += [d for d, _, _ in TYPES.values() if d]
    for t, args in enumerate(SIGS):
        out.append('static void call_%d(void) {' % t)
        for k, a in enumerate(args):
            out.append('  union { %s v; unsigned w[%d]; } a%d;'
                       % (TYPES[a][1], max(MARK_WORDS, TYPES[a][2] // 4), k))
            out.append('  { int j; for (j = 0; j < %d; j++) a%d.w[j] = 0x%xu + j; }'
                       % (MARK_WORDS, k, mark(t, k, 0)))
        out.append('  ((void (*)(%s))spyp)(%s);'
                   % (', '.join(TYPES[a][1] for a in args),
                      ', '.join('a%d.v' % k for k in range(len(args)))))
        out.append('  dump(%d);' % t)
        out.append('}')
    out.append('void run(void) {')
    out += ['  call_%d();' % t for t in range(len(SIGS))]
    out.append('}')
    open(path, 'w').write('\n'.join(out) + '\n')


def check(path):
    seen = {}
    for line in open(path):
        p = line.split()
        if len(p) == 2 and p[0].startswith('6'):
            tag = int(p[0], 16)
            seen.setdefault((tag >> 8) & 0xffff, {})[tag & 0xff] = int(p[1], 16)
    bad = words = 0
    for t, args in enumerate(SIGS):
        if t not in seen:
            print('MISSING %s' % ' '.join(args))
            bad += 1
            continue
        cur = 0
        for k, a in enumerate(args):
            size = TYPES[a][2]
            n = (size + 3) // 4
            if n > 1:
                cur = ((cur + n + 1) & ~1) - n
            for j in range(min(n, MARK_WORDS)):
                slot = cur + n - 1 - j
                if slot >= DUMP_WORDS:
                    continue
                mask = (1 << (8 * min(4, size - 4 * j))) - 1
                words += 1
                if (seen[t][slot] ^ mark(t, k, j)) & mask:
                    bad += 1
                    print('MISMATCH (%s) argument %d word %d: slot %d holds %08x'
                          % (' '.join(args), k, j, slot, seen[t][slot]))
            cur += n
    print('%d signatures, %d argument words, %d mismatches'
          % (len(SIGS), words, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'gen':
        gen(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'check':
        sys.exit(check(sys.argv[2]))
    else:
        sys.exit(__doc__ or 'usage: slots.py gen OUT.c | slots.py check RUN.out')
