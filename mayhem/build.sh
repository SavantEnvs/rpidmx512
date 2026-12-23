#!/usr/bin/env bash
#
# mayhem/build.sh — builds upstream's linux_artnet, linux_osc and linux_ddp app trees (upstream's own
# Makefiles and every lib-* they link) with clang. linux_artnet is built twice: with normal flags for
# the functional oracle (mayhem/test_artnet), and with ASan+UBSan+SanCov for the fuzz harnesses; linux_osc
# and linux_ddp once, sanitized. The harnesses replace main.o and link the same objects; only the UDP
# socket layer is mocked (mayhem/mock_udp.cpp).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
APP=linux_artnet   # the app tree being built; set per build below

# Upstream's Makefiles hard-code g++-16/gcc-16, -std=c++23 and -Werror. Pass our compilers on the make
# command line, through thin wrappers that (a) drop -Werror (clang warns where gcc 16 does not),
# (b) add the stub gpiod.h (Debian ships libgpiod 2, upstream wants the v1 API; gpio.cpp is hardware
# only) and (c) add the per-build flags. The wrappers call clang by name through PATH.
WRAP="$(mktemp -d)"
trap 'rm -rf "$WRAP"' EXIT
mkwrap() { # <name> <real compiler> <flags...>
  local name="$1" real="$2"; shift 2
  cat > "$WRAP/$name" <<WRAPPER
#!/bin/bash
args=()
for a in "\$@"; do case "\$a" in -Werror) ;; *) args+=("\$a");; esac; done
exec $real $* -isystem $SRC/mayhem/stubs -w "\${args[@]}"
WRAPPER
  chmod +x "$WRAP/$name"
}

clean_tree() {
  rm -rf "$SRC"/lib-*/build_linux "$SRC"/lib-*/lib_linux "$SRC/$APP/build_linux" "$SRC/$APP/$APP" "$SRC/$APP/linux.lst"
}
make_app() { make -C "$SRC/$APP" -j"$MAYHEM_JOBS" CC="$WRAP/cc" CPP="$WRAP/cxx" LGPIOD= >/dev/null; }

# The compile and link lines upstream's make would run for src/main.cpp: reused for our harnesses
# so they get exactly the same defines and include paths.
make_n() { make -C "$SRC/$APP" -n -W src/main.cpp CC="$WRAP/cc" CPP="$WRAP/cxx" LGPIOD=; }
compile_line() { make_n | grep -- ' -c src/main.cpp -o ' | head -1; }
link_libs() { make_n | grep -- " -o $APP " | sed "s/.* -o $APP //; s/-lgpiod//"; }

compile_obj() { # <source relative to $APP/> <output.o>
  local line; line="$(compile_line)"
  line="${line// src\/main.cpp -o build_linux\/src\/main.o/ $1 -o $2}"
  (cd "$SRC/$APP" && eval "$line")
}

link_harness() { # <harness name> <engine object or flags> <output>
  (cd "$SRC/$APP" && eval "$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $2 -Wl,--allow-multiple-definition $OBJDIR/$1.o $OBJDIR/mock_udp.o $OBJDIR/lsan_off.o $(compgen -G 'build_linux/lib/*.o' || true) $(link_libs) -o $3")
}

OBJDIR="$(mktemp -d)"
trap 'rm -rf "$WRAP" "$OBJDIR"' EXIT

# ---- 1) functional oracle, normal flags (no sanitizers) -------------------------------------------
mkwrap cc "$CC" $COVERAGE_FLAGS; mkwrap cxx "$CXX" $COVERAGE_FLAGS
APP=linux_artnet
clean_tree
make_app
compile_obj ../mayhem/mock_udp.cpp "$OBJDIR/mock_udp.o"
compile_obj ../mayhem/test_artnet.cpp "$OBJDIR/test_artnet.o"
(cd "$SRC/$APP" && eval "$CXX $COVERAGE_FLAGS -Wl,--allow-multiple-definition $OBJDIR/test_artnet.o $OBJDIR/mock_udp.o build_linux/lib/*.o $(link_libs) -o /mayhem/test_artnet")

# ---- 2) fuzz builds: whole tree instrumented (sanitizers + SanCov), DWARF <= 3 --------------------
FUZZ_FLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
mkwrap cc "$CC" $FUZZ_FLAGS; mkwrap cxx "$CXX" $FUZZ_FLAGS
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OBJDIR/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJDIR/standalone_main.o"

build_harnesses() { # <app> <harness...>
  APP="$1"; shift
  clean_tree
  make_app
  compile_obj ../mayhem/mock_udp.cpp "$OBJDIR/mock_udp.o"
  for h in "$@"; do
    compile_obj "../mayhem/$h.cpp" "$OBJDIR/$h.o"
    link_harness "$h" "$LIB_FUZZING_ENGINE" "/mayhem/$h"
    link_harness "$h" "$OBJDIR/standalone_main.o" "/mayhem/$h-standalone"
  done
}

build_harnesses linux_artnet fuzz_artnet fuzz_e131 fuzz_http fuzz_params fuzz_showfile
build_harnesses linux_osc fuzz_osc
build_harnesses linux_ddp fuzz_ddp
ls -la /mayhem/test_artnet /mayhem/fuzz_*
