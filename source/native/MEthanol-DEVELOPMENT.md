# MEthanol — development candidate

Native ID6 ethanol blend planner for 1280×480 displays. This is a development branch, not an installable release.

Design: read-only MHD+ active ethanol and OBD fuel level, independent manual fallbacks, target presets/custom blend, full/partial fill, editable measured pump composition and tank capacity, liters/US gallons, persistent preferences and an explicitly locked pre-refueling plan. Active ethanol may not equal sensor ethanol if overridden. Nominal capacity is an estimate; never top off after nozzle shutoff. Use only blends supported by the tune and fuel system.

Release gates: host tests, native QNX compile/link with matching BMW ABI, collision-free port/surface allocation, verified Park/CDS mapping, rotary controller and camera/PDC preemption tests, actual sensor verification, and installer/uninstaller/recovery validation. No vehicle writes or safety interlock bypasses.

## Linux build inputs

From `source/native`, use Python 3 with Pillow and pyelftools (tested with pyelftools 0.32). Install Arial regular and bold locally. The font lookup checks `private/fonts`, `~/.local/share/fonts` and `/usr/share/fonts/truetype/msttcorefonts`. Use `arial.ttf` and `arialbd.ttf` in the private directory. Keep fonts and captured binaries out of commits.

Place the matching App and Core frameworks in `frameworks/`, and the captured math, socket and C++ libraries in `runtime/`. Add `libc.so.3` there for linked import checks. Validate the capture with the firmware-specific command below before building.

For the upstream snapshot at `2043ab9`, use the [v2.0.1 image archives](https://github.com/CalgonDD/Custom-ID6-Apps/releases/download/v2.0.1/ID6-App-Files.zip) from the original project. Verify the outer archive SHA-256 against `02d49dc9f2c86504dea225069c65ee31bc3396a9511f285313483b8afd869e1e`. Extract only `payload/<app>/<app>_ALL_Images.zip` to a separate, flat directory. Keep the tracked screen packs from the checkout.

```sh
make -f Makefile.methanol check-pack
python3 tests/test_methanol_accents.py --release-plugin /absolute/path/to/image-archives
```

These checks generate development artwork and verify the combined map in memory. The QNX build also needs a licensed SDP and a reviewed target configuration.

## Host validation on 2026-12-16

Windows host with Zig 0.13.0, Python 3.13, Pillow 13, Node 24 and Go 1.27.3. Make and Cygwin were absent, so the test executables were compiled directly. Commands below use shell notation with temporary tool paths omitted. Run from `source/native` with `build-me` present.

```sh
set -e
for suite in mix state properties advanced; do
  zig cc -O2 -UNDEBUG -std=c99 -Wall -Wextra -Werror -pedantic -Isrc src/methanol_mix.c src/methanol_state.c src/methanol_ui.c tests/test_methanol_$suite.c -lm -o build-me/test_$suite.exe
  ./build-me/test_$suite.exe
done
for unit in state mix ui; do
  zig cc -O2 -UNDEBUG -std=c99 -Isrc -c src/methanol_$unit.c -o build-me/$unit.o
done
zig c++ -std=gnu++98 -UNDEBUG -Wall -Wextra -Werror -fno-exceptions -fno-rtti -Itests/stubs -Isrc tests/test_methanol_plugin.cpp build-me/mix.o build-me/ui.o build-me/state.o -o build-me/plugin-test.exe
./build-me/plugin-test.exe
python3 tests/test_methanol_resources.py
python3 tests/test_methanol_pack.py
python3 tests/test_upstream_ports.py
node tests/test_methanol_tester.js
bash -n build-methanol.sh
cd ..
go test display.go display_methanol_test.go -v
go vet ./...
python3 -m unittest discover -s tools -p 'test_*.py'
node tools/test_trust_flow.js
node tools/test_android_shim.js
node --check web/app.js
```

These checks passed, including 100,000 generated blends, dispatcher simulation, 53 action bindings, six display geometries and six upstream Python tests. The Node controller test uses a simulated button list. Browser rendering and vehicle hardware were not exercised.

The following compile-only checks passed against the repository SDK headers. These synthetic test definitions are unrelated to target configuration and must never be used for deployment.

```sh
# From source/native
compile_host() {
  zig c++ -target x86_64-linux-gnu -std=gnu++98 -Wall -Wextra -Werror -c -Isrc -Isdk -DME_COLLECTOR_PORT=61001 -DME_SCREEN_CONTROL_PORT=61002 -DME_SCREEN_STATUS_PORT=61003 -DME_SCREEN_SURFACE=0 "$@" src/methanol.cpp
}
compile_host -o build-me/park.o
compile_host -o build-me/plugin.o '-DME_DRIVE_CDS_PAYLOAD="host-drive"' -DME_ENABLE_CDS_CAPACITY=1
```

## POSIX follow-up on Windows

The initial Go run lacked a POSIX compiler. A temporary user-local Cygwin installation supplied GCC/G++ 14, Make, Python 3 with Pillow and MinGW-w64 for Go's race detector. The following checks passed from `source/native` with Cygwin on PATH and Node available.

```sh
make -f Makefile.methanol clean check check-pack CC=gcc CXX=g++
node tests/test_methanol_tester.js
sh -n build-methanol.sh
bash -n build-methanol.sh
```

For the upstream suite, keep the sibling `android` directory with the source tree. Use a separate test copy with the complete matching release payload under `source/payload` and the app image archives under `source/native/plugin`. This run used upstream v2.0.0 `ID6-App-Files.zip` (SHA-256 `36e6002038478f6491242a59767a1035fec549434ddc9c2118eb6a81236bf097`). Keep these release inputs out of commits.

Run `python tools/test_windows.py --posix-bin C:/path/to/cygwin/bin` from `source` with Windows Python, Pillow, Node and Go available. Run only one native worker suite at a time because test copies share the diagnostic lease. Windows Python handles the transport timing and MShift/MHD pixel comparisons. Cygwin Python runs the parent-sensitive worker tests. Without Arial Narrow Bold, the MShift gear comparison uses the hash-checked M Apps reference layers. Regenerating the original gear artwork still requires the font.

All host groups passed across staged runs. The native Makefile recipe was resumed in sections after setup and test fixes. Overlapping runs caused lease contention. Serial reruns passed all 18 BM3 worker tests, the MStrobe golden comparison (the other 91 tests had passed), and all 16 transport tests. The rebuilt collectors also passed the 40 MHD transport, drive-app and MCodes checks. No reference files or time limits were changed.

The remaining Windows checks passed from `source` with the compiler environment from `tools/test_windows.py`.

```sh
go test -race -timeout 18m ./...
go test -count=1 -race -timeout 18m ./...
go vet ./...
python -m unittest discover -s tools -p 'test_*.py'
node tools/test_trust_flow.js
node tools/test_android_shim.js
node --check web/app.js
```

## Private input and ARM compatibility checks

After `make -f Makefile.methanol check-pack`, run `python -B tests/test_methanol_accents.py --release-plugin /path/to/public/native/plugin` with the matching upstream image archives. The test builds the combined MTools map in memory and compares every existing rule and file hash with the checked-in public map. It does not replace any shared files.

Start with `python -B tools/build_methanol.py --check-compiler` from `source/native`. This independent check needs Python with pyelftools and the licensed SDP. It compiles a C object, links a C++98 executable, verifies the QNX 6.5 headers and GCC 4.4.2 macros in both languages, and checks the ARM ELF format and QNX loader. All probe files live in a temporary directory. The production build repeats this probe before compiling MEthanol. A wrapper named qcc alone cannot establish compiler compatibility.

When the compiler and private files are available, keep the reviewed target header outside the checkout or under the ignored `source/native/private/` directory. Keep firmware, logs, SDK files and emulator images outside the checkout.

Run from `source/native`. The Python builder works with Windows or Linux host paths. The shell entry point delegates to the same builder using `PYTHON` or `python3`. Install `pyelftools` in that interpreter. Set `NBTEVO_FRAMEWORKS_DIR` to the absolute private directory containing the two BMW frameworks. Set `NBTEVO_RUNTIME_DIR` to the directory containing all three runtime overrides if using captured runtimes. Both variables can point to the same directory. Without overrides, the linker uses the SDP runtimes.

```sh
python -B tests/test_methanol_build.py
python tools/build_methanol.py --check-inputs --firmware NBTevo_P18362I
python tools/build_methanol.py --check-object build-me/combined-check.o --firmware NBTevo_P18362I
```

Use the actual firmware identifier for each capture. The supplied P18362I pair matched both SHA-256 entries for that profile. ELF checks passed for both frameworks and the captured math, socket and C++ libraries. A different firmware and an incompatible libc++ object were rejected. Both upstream MBoost worker binaries passed the QNX loader check. These results establish file identity and static symbol availability only.

The optional object check above used Zig 0.13 with GNU ARM Linux libstdc++ 12 headers. Set `GNU_HEADERS` to the directory containing `string` and the `arm-linux-gnueabi` subdirectory. This is a compile-only Linux experiment using synthetic test constants. Never use its objects or definitions in a QNX build.

```sh
set -e
mkdir -p build-me
for unit in gauge_core methanol_mix methanol_state methanol_ui collector dash_screen diag_link; do
  zig cc -target arm-linux-gnueabi -mcpu=cortex_a9 -std=c99 -O2 -fPIC -Wall -Wextra -Werror -c -Isrc src/$unit.c -o build-me/arm-$unit.o
done
arm_check() {
  zig c++ -target arm-linux-gnueabi -mcpu=cortex_a9 -nostdinc++ -isystem "$GNU_HEADERS" -isystem "$GNU_HEADERS/arm-linux-gnueabi" -D_GLIBCXX_USE_CXX11_ABI=0 -std=gnu++98 -O2 -fPIC -fno-exceptions -fno-strict-aliasing -Wall -Wextra -Werror -c -Isrc -Isdk -DME_COLLECTOR_PORT=61001 -DME_SCREEN_CONTROL_PORT=61002 -DME_SCREEN_STATUS_PORT=61003 -DME_SCREEN_SURFACE=0 "$@" src/methanol.cpp
}
arm_check -o build-me/gnu-check.o
arm_check -o build-me/gnu-drive.o '-DME_DRIVE_CDS_PAYLOAD="host-drive"' -DME_ENABLE_CDS_CAPACITY=1
zig cc -target arm-linux-gnueabi -nostdlib -r build-me/gnu-check.o build-me/arm-gauge_core.o build-me/arm-methanol_mix.o build-me/arm-methanol_state.o build-me/arm-methanol_ui.o -o build-me/combined-check.o
python tools/build_methanol.py --check-object build-me/gnu-drive.o
python tools/build_methanol.py --check-object build-me/combined-check.o
```

All 49 BMW imports matched in both configurations. The default libc++ version of `getCapabilities` did not match the framework's legacy GNU string ABI. The QNX audio source requires the SDP's `sys/asoundlib.h` and cannot be built with these Linux headers.

For the development build, set `QNX_HOST`, `QNX_TARGET`, `QNX_CONFIGURATION` for licensed SDP 6.5 and `ME_CONFIG_HEADER` to the absolute path of the reviewed configuration. It needs three reserved UDP ports and a nonzero reserved screen surface. Verify the transmission Park reply, zero speed and pipe availability on each target before deployment. Keep the optional Drive and capacity inputs disabled until verified.

```sh
python tools/build_methanol.py --firmware NBTevo_P18362I
python tests/test_methanol_pack.py
```

The first command stopped before compilation because qcc and the reviewed header were unavailable. A successful build would write three development binaries under `out/methanol-dev` after ELF checks. The second command passed and regenerated the separate full-screen resources under `build-me/pack/plugin`. Never replace the shared accent map with the test map. Target linking, parked lifecycle testing, framework ABI behavior, controller and camera checks, sensor validation and installer review remain open.

## QNX 6.5 ARM emulation follow-up

To check linked binaries offline, point the two private input variables above at the matching framework and runtime directories. Include the target's `libc.so.3` alongside the three runtime libraries. For example, after a development build with a P18362I profile, run the following from `source/native`.

```sh
python -B tools/build_methanol.py --firmware NBTevo_P18362I --check-linked \
  out/methanol-dev/libMEthanol.so out/methanol-dev/mboost-collector-qnx out/methanol-dev/dash-screen-qnx
```

The checker reads ELF metadata without executing the files. It compares each binary's required global imports only with its own direct dependencies. It rejects unrecognized library names and can read the dynamic segment of a stripped QNX runtime. On the experimental P18362I guest build, 101 plugin imports, 86 collector imports and 59 screen imports matched by name. This does not check symbol versions, runtime-selected libraries, object layouts or actual HMI behavior. Repeat for each firmware with its own authorized inputs.

The [isolated test harness](tests/qnx_methanol/README.md) ran under QEMU with LLVM-generated ARM objects and the QNX 2.19 linker. Two fresh boots with strict alignment passed all four planner suites, collector demo, offscreen pixel comparisons and three descriptor load/close cycles each for MEthanol and the MBoost control. All 49 imported BMW symbol names resolved. The test host's runtime order affected process shutdown. The opposite order crashed even without a plugin.

These results apply to the isolated test host. No BMW dispatcher was instantiated. The separate release requirements above still apply, including the reviewed configuration, licensed qcc build and vehicle lifecycle checks.

The native receiver now retries a failed loopback bind on a settled, eligible tick with the same bounded backoff as worker launch failures. Retries preserve in-memory edits. The QNX lifecycle test uses a separate loopback peer to verify both signal masks, worker exit, invalidation, PDC blocking, restart and focus loss. It does not exercise the real diagnostic lease or gateway.

The plugin rejects known port and surface conflicts at compile time. Recheck assignments against the current upstream tree before allocating resources. The host dispatcher replays the P18362I Park envelope without defining a production Park mapping. PDC 1 and unrecognized statuses block input. PDC 0 and 2 release only the PDC hold.
