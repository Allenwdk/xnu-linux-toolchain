#!/usr/bin/env bash
#
# Build the Linux XNU build toolchain into a prefix.
#
#   ./bootstrap.sh [--prefix DIR] [--jobs N] [--fetch-only]
#
# Produces:
#   $PREFIX/bin/        the shims (iig, plutil, xcrun, ld, ar, ...) plus the
#                       tools built here: mig, migcom, lzfse, unifdef, ninja,
#                       tcsh
#   $PREFIX/lib/        libhostcompat.a for xnu's SETUP host tools, plus
#                       libdispatch.so and libBlocksRuntime.so for ld64
#   $PREFIX/include/    the compat/ header shims, Block.h, dispatch/
#   $PREFIX/cctools/    cctools-port: Apple's ld64, ar, strip, nm, otool,
#                       lipo, libtool, nmedit, codesign_allocate, ranlib
#
# Everything outside $PREFIX is a system dependency; the checklist is in
# README.md. Run this once, then `source env.sh`.
#
set -euo pipefail

PREFIX=${XNU_LINUX_PREFIX:-$HOME/.local/xnu-linux}
JOBS=${JOBS:-$(nproc)}
CC_HOST=${CC_HOST:-cc}
FETCH_ONLY=0
WORK=${XNU_LINUX_WORK:-$PREFIX/src}
REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

while [ $# -gt 0 ]; do
  case "$1" in
    --prefix) PREFIX=$2; shift 2;;
    --jobs) JOBS=$2; shift 2;;
    --fetch-only) FETCH_ONLY=1; shift;;
    -h|--help) sed -n '2,20p' "$0"; exit 0;;
    *) echo "bootstrap.sh: unknown option $1" >&2; exit 2;;
  esac
done

log() { printf '\n== %s\n' "$*"; }
need() { command -v "$1" >/dev/null 2>&1 || { echo "bootstrap.sh: missing $1 -- $2" >&2; exit 1; }; }

log "checking system dependencies"
need git    'install git'
need cmake  'install cmake'
need make   'install make'
need clang  'install clang 10 or newer'
need python3 'install python3'
need flex   'install flex'
need bison  'install bison'
need autoconf 'install autoconf'
need automake 'install automake'
need pkg-config 'install pkg-config'

# cctools-port's ld64 is written against Apple's libdispatch and the Blocks
# runtime. Those are not distro packages anywhere common (and a bare
# `ldconfig -p | grep libdispatch` matches libGLdispatch, which is nothing to do
# with it), so the next section builds them from source instead of looking for
# them on the system.

mkdir -p "$PREFIX/bin" "$PREFIX/cctools" "$WORK"

clone() { # <dir> <url> <branch>
  if [ ! -d "$WORK/$1/.git" ]; then
    git clone --depth 1 ${3:+--branch "$3"} "$2" "$WORK/$1"
  fi
}

if [ "$FETCH_ONLY" = 1 ]; then
  log "fetching sources"
  clone mig https://github.com/markmentovai/bootstrap_cmds.git cross_platform
  clone libdispatch https://github.com/apple/swift-corelibs-libdispatch.git
  clone cctools-port https://github.com/tpoechtrager/cctools-port.git
  clone lzfse https://github.com/lzfse/lzfse.git
  clone unifdef https://github.com/fanf2/unifdef.git
  clone ninja https://github.com/ninja-build/ninja.git
  clone tcsh https://github.com/tcsh-org/tcsh.git
  exit 0
fi

log "building mig / migcom (bootstrap_cmds)"
clone mig https://github.com/markmentovai/bootstrap_cmds.git cross_platform
(
  cd "$WORK/mig"
  autoreconf --install >/dev/null
  ./configure --prefix="$PREFIX" >/dev/null
  make -j"$JOBS" CFLAGS="-std=gnu17" >/dev/null
  install -m755 migcom.tproj/migcom "$PREFIX/bin/migcom"
  install -m755 migcom.tproj/mig.sh "$PREFIX/bin/mig"
)

log "building lzfse"
clone lzfse https://github.com/lzfse/lzfse.git
(
  cd "$WORK/lzfse"
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 >/dev/null
  cmake --build build -j"$JOBS" >/dev/null
  install -m755 build/lzfse "$PREFIX/bin/lzfse"
)

log "building unifdef"
clone unifdef https://github.com/fanf2/unifdef.git
(
  cd "$WORK/unifdef"
  # unifdef.c names a variable `constexpr`, which C23 made a keyword. Both gcc
  # and clang now default to a C23 mode, so pin the language level.
  make -j"$JOBS" CC="$CC_HOST" CFLAGS="-O2 -std=gnu17" >/dev/null
  install -m755 unifdef "$PREFIX/bin/unifdef"
)

log "building ninja"
# xnu's build and the project's kernel preflight both want ninja on PATH. It is
# not a given on a bare system either, so the prefix provides it.
clone ninja https://github.com/ninja-build/ninja.git
(
  cd "$WORK/ninja"
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 >/dev/null
  cmake --build build -j"$JOBS" >/dev/null
  cmake --install build >/dev/null
)

log "building tcsh (xnu's SETUP/config/doconf is a csh script)"
clone tcsh https://github.com/tcsh-org/tcsh.git
if [ -x "$WORK/tcsh/configure" ] || [ -f "$WORK/tcsh/configure.ac" ]; then
  (
    cd "$WORK/tcsh"
    [ -x ./configure ] || sh ./configure.gnu >/dev/null 2>&1 || autoreconf --install >/dev/null
    ./configure --prefix="$PREFIX" >/dev/null
    make -j"$JOBS" CFLAGS="-std=gnu17" >/dev/null
    install -m755 tcsh "$PREFIX/bin/tcsh"
  )
fi

log "building libdispatch + BlocksRuntime (cctools ld64 links both)"
# swift-corelibs-libdispatch builds libdispatch.so and libBlocksRuntime.so
# together and installs the Block.h / dispatch/ headers alongside them. They go
# into $PREFIX so cctools picks them up via -L/-Wl,-rpath below and the finished
# tools keep working without LD_LIBRARY_PATH.
clone libdispatch https://github.com/apple/swift-corelibs-libdispatch.git
(
  cd "$WORK/libdispatch"
  cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DCMAKE_C_COMPILER=clang \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DINSTALL_PRIVATE_HEADERS=ON >/dev/null
  cmake --build build -j"$JOBS" >/dev/null
  cmake --install build >/dev/null
)

log "building cctools-port"
clone cctools-port https://github.com/tpoechtrager/cctools-port.git
(
  cd "$WORK/cctools-port/cctools"
  # -Wl,-rpath is what keeps the tools finding libdispatch after the build
  # tree is gone; without it they only run while a matching LD_LIBRARY_PATH
  # is set.
  # ld64 is written with blocks, so this cannot be built with gcc
  CC=clang CXX=clang++ \
  LDFLAGS="-L$PREFIX/lib -Wl,-rpath,$PREFIX/lib" \
  CPPFLAGS="-I$PREFIX/include" \
  ./configure --prefix="$PREFIX/cctools" >/dev/null
  make -j"$JOBS" >/dev/null
  make install >/dev/null
  # the kernel's SETUP tools include <mach-o/*.h>; cctools ships them but its
  # `make install` does not
  mkdir -p "$PREFIX/cctools/include"
  cp -r include/. "$PREFIX/cctools/include/"
)

log "building hostcompat"
# xnu's SETUP host tools (kextsymboltool, setsegname) are host programs that
# expect macOS headers: they call libSystem's Mach-O byte-swap helpers and a few
# BSD calls glibc does not declare, and they include libc.h, copyfile.h and
# mach/*. linux-host-tools.patch routes them through HOST_COMPAT_CFLAGS /
# HOST_COMPAT_LIBS, which env.sh points at this prefix.
#
# compat/ carries all of that -- the swap library and every header shim the
# tools include -- so no Apple SDK is needed. Availability.h is the one header
# that still comes from the xnu tree (EXTERNAL_HEADERS); env.sh leaves
# $(SRCROOT) in the flags for make to expand.
mkdir -p "$PREFIX/include/compat" "$PREFIX/lib"
# mach_o_abi.h carries the handful of Mach-O structures hostcompat swaps, so
# this builds without an Apple SDK; only nlist.h is taken from cctools.
"$CC_HOST" -O2 -Wall -c \
  -I"$REPO/compat" -I"$PREFIX/cctools/include" \
  -o "$WORK/hostcompat.o" "$REPO/compat/hostcompat.c"
ar rcs "$PREFIX/lib/libhostcompat.a" "$WORK/hostcompat.o"
# headers only -- hostcompat.c is source, not something the tools include
cp -f "$REPO"/compat/*.h "$PREFIX/include/compat/"
for _d in architecture libkern mach; do
  [ -d "$REPO/compat/$_d" ] || continue
  mkdir -p "$PREFIX/include/compat/$_d"
  cp -f "$REPO"/compat/"$_d"/*.h "$PREFIX/include/compat/$_d/"
done
unset _d

log "installing shims"
# --remove-destination: a shim may already be a symlink from a previous run,
# and cp otherwise refuses to overwrite through it. csh is created below rather
# than kept in toolchain/, where a link to the built tcsh would dangle.
cp -f --remove-destination "$REPO"/toolchain/* "$PREFIX/bin/"
cp -f "$REPO/env.sh" "$PREFIX/env.sh"
chmod +x "$PREFIX/bin/"*
ln -sf tcsh "$PREFIX/bin/csh"

log "done"
echo
echo "  prefix : $PREFIX"
echo "  next   : source $REPO/env.sh"
echo
"$PREFIX/bin/migcom" -version 2>/dev/null | head -1 || true
"$PREFIX/cctools/bin/ld" -v 2>&1 | head -1 || true
