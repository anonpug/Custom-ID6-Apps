#!/bin/sh
# SPDX-License-Identifier: MIT
# Development build only. No installer or deployment steps.
set -eu
cd "$(dirname "$0")"
: "${ME_CONFIG_HEADER:?Set ME_CONFIG_HEADER to an absolute, reviewed target configuration header}"
case "$ME_CONFIG_HEADER" in /*) ;; *) echo 'ME_CONFIG_HEADER must be an absolute path' >&2; exit 1;; esac
test -f "$ME_CONFIG_HEADER" || { echo 'Missing ME_CONFIG_HEADER' >&2; exit 1; }
export QNX_HOST="${QNX_HOST:-/opt/qnx650/host/linux/x86}"
export QNX_TARGET="${QNX_TARGET:-/opt/qnx650/target/qnx6}"
export QNX_CONFIGURATION="${QNX_CONFIGURATION:-/etc/qnx}"
export PATH="$QNX_HOST/usr/bin:$PATH"
command -v qcc >/dev/null || { echo 'Missing QNX compiler (qcc)' >&2; exit 1; }
frameworks="${NBTEVO_FRAMEWORKS_DIR:-$PWD/frameworks}"
runtime="${NBTEVO_RUNTIME_DIR:-$PWD/runtime}"
for lib in libAppFramework.A.so libCoreFramework.A.so; do
    test -f "$frameworks/$lib" || { echo "Missing private framework: $frameworks/$lib" >&2; exit 1; }
done
out=out/methanol-dev
mkdir -p "$out"
for pair in libm.so:libm.so.2 libsocket.so:libsocket.so.3 libstdc++.so:libstdc++.so.6; do
    name=${pair%:*}; versioned=${pair#*:}
    if test -f "$runtime/$versioned"; then ln -sf "$runtime/$versioned" "$out/$name"; fi
done
c() { qcc -V4.4.2,gcc_ntoarmv7le -Wc,-std=c99 -Wall -Wextra -Werror "$@"; }
cxx() { qcc -V4.4.2,gcc_ntoarmv7le_gpp -lang-c++ -Wc,-std=gnu++98 -Wall -Wextra -Werror "$@"; }
for src in gauge_core methanol_mix methanol_state methanol_ui; do
    c -Isrc -O2 -fPIC -c "src/$src.c" -o "$out/$src.o"
done
cxx -Isrc -Isdk -O2 -fno-strict-aliasing -fno-exceptions -fPIC -shared \
    "-DME_TARGET_CONFIG=\"$ME_CONFIG_HEADER\"" src/methanol.cpp \
    "$out/gauge_core.o" "$out/methanol_mix.o" "$out/methanol_state.o" "$out/methanol_ui.o" \
    "$frameworks/libAppFramework.A.so" "$frameworks/libCoreFramework.A.so" -L"$out" -lm -lsocket \
    -Wl,--allow-shlib-undefined -Wl,-soname,libMEthanol.so -o "$out/libMEthanol.so"
c -Isrc -O2 src/collector.c src/boost_tone.c "$out/gauge_core.o" src/diag_link.c src/most/*.c \
    -L"$out" -lm -lsocket -o "$out/mboost-collector-qnx"
c -Isrc -O2 src/dash_screen.c -lsocket -o "$out/dash-screen-qnx"
printf '%s\n' "Development binaries in $out. Not an installable or validated release."
