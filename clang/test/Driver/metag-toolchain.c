// The META target: unsigned plain char, no frame pointer, the GNU assembler
// and linker for the core (metag-linux-as, metag-linux-ld), and C++ without
// exceptions or RTTI unless asked for.

// RUN: %clang --target=metag -### -c %s 2>&1 | FileCheck --check-prefix=CC1 %s
// CC1: "-cc1" "-triple" "metag"
// CC1-SAME: "-mframe-pointer=none"
// CC1-SAME: "-no-integrated-as"
// CC1-SAME: "-fno-signed-char"
// CC1: metag-linux-as" "-o" "{{[^"]*}}.o" "{{[^"]*}}.s"

// RUN: %clang --target=metag -### -c -fsigned-char %s 2>&1 | FileCheck --check-prefix=SIGNED %s
// SIGNED-NOT: "-fno-signed-char"

// RUN: %clang --target=metag -### -c -Wa,--defsym,A=1 %s 2>&1 | FileCheck --check-prefix=WA %s
// WA: metag-linux-as" "--defsym" "A=1" "-o"

// RUN: %clang --target=metag -### -c -x c++ %s 2>&1 | FileCheck --check-prefix=CXX %s
// CXX: "-fno-rtti"
// CXX-NOT: "-fcxx-exceptions"

// RUN: %clang --target=metag -### -c -x c++ -fexceptions -frtti %s 2>&1 | FileCheck --check-prefix=CXXON %s
// CXXON-NOT: "-fno-rtti"
// CXXON: "-fcxx-exceptions"

// Headers come from the compiler itself and, when one is given, from the
// sysroot; the build machine's own directories are never searched.
// RUN: %clang --target=metag -### -c %s 2>&1 | FileCheck --check-prefix=INC %s
// INC: "-internal-isystem" "{{[^"]*}}{{/|\\}}include"
// INC-NOT: "-internal-isystem"
// INC-NOT: "/usr/include"

// RUN: %clang --target=metag --sysroot=/sys/root -### -c -x c++ %s 2>&1 | FileCheck --check-prefix=SYSROOT %s
// SYSROOT: "-internal-isystem" "/sys/root{{/|\\}}include{{/|\\}}c++{{/|\\}}v1"
// SYSROOT-SAME: "-internal-isystem" "{{[^"]*}}{{/|\\}}include"
// SYSROOT-SAME: "-internal-isystem" "/sys/root{{/|\\}}include"

// RUN: %clang --target=metag --sysroot=/sys/root -nostdinc -### -c %s 2>&1 | FileCheck --check-prefix=NOINC %s
// NOINC-NOT: "-internal-isystem"

// Nothing is linked that the command line does not name.
// RUN: %clang --target=metag -### %s -o prog.elf -L/lib/dir -T x.ld -Wl,-Map,x.map -e _start -lfoo 2>&1 | FileCheck --check-prefix=LINK %s
// LINK: metag-linux-ld" "-o" "prog.elf" "-L/lib/dir" "-T" "x.ld" "{{[^"]*}}.o" "-Map" "x.map" "-e" "_start" "-lfoo"{{$}}

int main(void) { return 0; }
