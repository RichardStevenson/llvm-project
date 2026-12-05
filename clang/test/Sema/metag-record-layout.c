// RUN: %clang_cc1 -triple metag -fsyntax-only -verify %s
// expected-no-diagnostics

// The META ABI (as the vendor GCC 4.2.4 port lays records out) aligns every
// struct and union to a word unless it is declared packed.  #pragma pack
// packs the members but does not lift the record's own alignment.

#define CHECK(T, Size, Align)                                                  \
  _Static_assert(sizeof(T) == Size, "size of " #T);                            \
  _Static_assert(_Alignof(T) == Align, "alignment of " #T)

struct c { char c; };
struct c3 { char c[3]; };
struct sc { short s; char c; };
union uc { char c; };
struct cl { char c; long long l; };
struct pc { char c; } __attribute__((packed));
struct ps { short s; char c; } __attribute__((packed));
#pragma pack(1)
struct p1 { char c; int i; };
#pragma pack()
struct hp { struct pc p; };
struct h3 { struct c3 a; char d; };
struct ac { struct c a[3]; };
struct bz { char a : 3; int : 0; char b : 3; };
struct em { };

CHECK(struct c, 4, 4);
CHECK(struct c3, 4, 4);
CHECK(struct sc, 4, 4);
CHECK(union uc, 4, 4);
CHECK(struct cl, 16, 8);
CHECK(struct pc, 1, 1);
CHECK(struct ps, 3, 1);
CHECK(struct p1, 8, 4);
CHECK(struct hp, 4, 4);
CHECK(struct h3, 8, 4);
CHECK(struct ac, 12, 4);
CHECK(struct bz, 8, 4);
CHECK(struct em, 0, 4);
_Static_assert(__builtin_offsetof(struct p1, i) == 1, "members are packed");
_Static_assert(__builtin_offsetof(struct h3, d) == 4, "nested struct is padded");

// The aligned attribute without a value means eight bytes.
struct bare_aligned { int x __attribute__((aligned)); };
_Static_assert(_Alignof(struct bare_aligned) == 8, "");
_Static_assert(sizeof(struct bare_aligned) == 8, "");
