#!/bin/sh
# SPDX-License-Identifier: MIT
# Inside the disposable Linux image builder only, with QNX binutils and private inputs in /w.
set -eu
cd /w
test -f test.build && grep -q '@@QNXRUN-START@@' test.build || exit 1
program() {
    name=$1
    shift
    armld -rpath-link /w --gc-sections --allow-shlib-undefined -dynamic-linker /usr/lib/ldqnx.so.2 \
        crt1.o crti.o crtbegin.o "$@" libc.so.3 libcS.a crtend.o crtn.o -o "$name"
}
for t in mix properties state advanced; do
    program "me$t" "test_methanol_$t.o" methanol_mix.o methanol_state.o methanol_ui.o eabi.o libm.so.2
done
program merender render.o eabi.o libm.so.2
program mepeer peer.o gauge_core.o eabi.o libm.so.2 libsocket.so.3
program menative native.o gauge_core.o methanol_mix.o methanol_state.o eabi.o libm.so.2 libsocket.so.3
program mecollect collector.o gauge_core.o boost_tone.o diag_link.o dsi_bind.o dsi_client.o \
    most_proto.o most_link.o eabi.o libm.so.2 libsocket.so.3
program mescreen dash_screen.o memory_buttons.o dsi_client.o dsi_bind.o eabi.o libsocket.so.3
# Keep both C++ runtimes resident in the test HOST. Reversing this order crashed
# even the empty control at exit. Do not change the plugin's dependencies.
for name in base reference meprobe; do
    object=$name
    if [ "$name" = meprobe ]; then object=probe; fi
    program "$name" "$object.o" eabi.o libecpp-ne.so.4 libstdc++.so.6 \
        libAppFramework.A.so libCoreFramework.A.so libm.so.2
done
armld -rpath-link /w -shared -soname libMEthanol.so -z defs --allow-shlib-undefined \
    crti.o crtbegin.o methanol.o gauge_core.o methanol_mix.o methanol_state.o methanol_ui.o \
    eabi.o libAppFramework.A.so libCoreFramework.A.so libstdc++.so.6 libm.so.2 libsocket.so.3 \
    libc.so.3 libcS.a crtend.o crtn.o -o libMEthanol.so
