#!/usr/bin/env bash
# Build the AMIPASS command-line tool on Linux.
#
#   ./build_linux.sh            normal (dynamic) release build  -> ./amipass_cli
#   ./build_linux.sh --static   statically linked release build (no libc dep)
#
# Override the compiler with CC=...  e.g.
#   CC=musl-gcc ./build_linux.sh --static   # fully portable static binary
#
# Release builds are stripped (no symbol table, no debug info). For a build
# with symbols kept for debugging, set DEBUG=1:
#   DEBUG=1 ./build_linux.sh
#
# --- Compatibility notes ---------------------------------------------------
# * A normal glibc binary is forward-compatible: build it on the OLDEST distro
#   you need to support and it will also run on newer ones (not the reverse).
# * The flags below deliberately avoid -march=native, so the result runs on any
#   x86-64 machine, not just the one that built it.
# * For a binary that runs on ANY Linux regardless of glibc version, do a static
#   build. This tool only uses fork/exec + file APIs (no NSS/getpwnam), so even
#   glibc's -static works cleanly here; musl-gcc gives the smallest, most
#   portable static ELF.
# ---------------------------------------------------------------------------
set -euo pipefail

CC="${CC:-gcc}"
SRC="decoder.c fwscan_common.c fwscan_posix.c main_cli.c"
OUT="amipass_cli"
CFLAGS="-std=c11 -O2 -Wall -Wno-format-truncation"
LDFLAGS=""

if [ "${DEBUG:-0}" = "1" ]; then
    CFLAGS="${CFLAGS} -g"
    echo "Debug build (symbols kept)."
else
    LDFLAGS="${LDFLAGS} -s"     # strip all symbols -> smaller release binary
fi

if [ "${1:-}" = "--static" ]; then
    LDFLAGS="${LDFLAGS} -static"
    echo "Static build with ${CC}."
else
    echo "Dynamic build with ${CC}."
fi

echo "Compiling ${OUT} ..."
# shellcheck disable=SC2086
"${CC}" ${CFLAGS} ${SRC} -o "${OUT}" ${LDFLAGS}

echo "Done -> ./${OUT}"
echo
echo "Run:"
echo "  ./${OUT} <firmware-image>    # runs UEFIExtract (must be on PATH or next to this tool)"
echo "  ./${OUT} --body <body.bin>   # decode an already-extracted body.bin (no UEFIExtract)"
