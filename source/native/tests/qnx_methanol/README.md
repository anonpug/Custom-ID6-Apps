# Isolated MEthanol ARM test

These tests exercise QNX 6.5 in software emulation. Keep every object, boot image and private library outside the source tree. **Never install the test plugin.** It uses test ports and surface zero. The peer sends synthetic Park reports. It cannot run as an in-car dashboard. The production build still requires the reviewed header and licensed QNX compiler.

## What ran

The Windows host lacked firmware virtualization for Docker/WSL2. The experiment used QEMU 11.1.4 software translation with no virtual network adapters. A Debian x86-64 guest ran the Linux-only QNX linker and image builder. An ARM guest booted the resulting image on the virt board with Cortex-A15 and 256 MiB RAM. The build used Zig 0.13's Clang, the QNX GNU 4.4.2 **headers**, stock ARM linker 2.19 and QNX runtime from the authorized [toolchain revision](https://github.com/luka-dev/qnx65-armv7-toolchain/tree/9c5340ad73a6f9b757ea6a169040179dfc633f68) and the private P18362I capture. Neither GCC 8.5 nor the release qcc compiler ran.

The isolated guest passed these checks.

| Guest process | Observed result |
| --- | --- |
| memix, meproperties, mestate, meadvanced | All exited 0, including 100,000 blend cases |
| mecollect | Two demo cycles on isolated loopback, exit 0 |
| mescreen | No arguments, expected usage exit 64 |
| merender | All indexed images loaded. Four offscreen frame hashes matched the host |
| menative | Recovered a busy port, received loopback readings, cleared live approvals after peer exit, deferred restart during PDC and stopped the second peer on focus loss |
| base | Empty host reached its exit handler and exited 0 |
| reference, meprobe | MBoost and MEthanol each passed three descriptor checks and exited 0 |

The screen worker's argument test does not exercise QNX Screen. The separate renderer draws at 1280 × 480 in memory. The loader reads the real descriptor and verifies factory pointers without calling them. No iDrive dispatcher, physical controller, live diagnostics or vehicle was involved.

## Repeating the checks

Run from `source/native` with Python 3, pyelftools, Pillow and authorized build inputs. Use an absolute private `LAB` path. Use a new objects directory each time. On Windows, resolve the SDK's POSIX include symlinks in a private copy before using Windows tools.

```sh
make -B -f Makefile.methanol CC=gcc CXX=g++ check check-pack
./build-me/test-render build-me/pack/plugin/MEthanol_screen.pak > "$LAB/frames.txt"
python tools/build_methanol.py --check-inputs --firmware NBTevo_P18362I
python tests/qnx_methanol/objects.py --zig "$ZIG" --include "$QNX_TARGET/usr/include" --out "$LAB/objects"
```

The remaining steps require an external VM harness. They describe the local run and are separate from the installer and ordinary host tests.

1. In a disposable Linux builder, place the objects, `link.sh`, local `test.build`, the armle-v7 CRT objects, `libcS.a`, SDK math/socket/C shared libraries and private BMW framework dependencies in `/w`. Expose the SDK's ARM EABI linker as `armld`. Run `sh /w/link.sh` with `/w` as the working directory. The old linker warns about EABI attribute 34. The compiler script checks the object metadata for strict alignment before linking.
2. Use the toolchain's QEMU BSP and `mkifs` workflow with its matching startup library, serial driver and QNX kernel. Use the captured runtime libraries for execution, including both C++ runtimes. Include the binaries from the link step, the matching upstream MBoost control library, all transitive dependencies and the **same** pack used for the host hash file. Do not share the IFS or temporary guest filesystem.
3. Include `/proc/boot/mepeer` with `[data=copy]` so the worker can launch repeatedly. Link `/lib/libc.so.3`, `/lib/libm.so.2` and `/lib/libsocket.so.3` to the corresponding files under `/proc/boot`. The worker sets its own library path. The peer checks the collector arguments and sends synthetic readings without connecting to a gateway. Include the QNX pipe manager. Start `pipe &` and wait for `/dev/pipe` before the checks. Enable only loopback in the disconnected guest. After the serial console and loopback are ready, use this startup script sequence inside the image. Keep the verbose process exit reports enabled.

```text
display_msg "@@QNXRUN-START@@"
mecollect --demo --cycles 2
mescreen
memix
meproperties
mestate
meadvanced
merender
menative
base
reference
meprobe
display_msg "@@QNXRUN-END@@"
```

4. Validate one complete serial log at a time. The checker rejects missing results, mismatched pixels, signals and late exit failures.

```sh
python tests/qnx_methanol/check_log.py "$LAB/serial.raw" "$LAB/frames.txt"
```

## Compatibility findings

- Generic LLD-linked executables faulted on startup. Linking the same planner code with the QNX linker and using two small ARM memory helpers instead of a complete extra runtime resolved the planner failures.
- In the emulator, loading GNU libstdc++ before libecpp-ne caused a shutdown fault in an empty control. Loading libecpp-ne first in the **test host** allowed clean shutdown. The plugin's dependency order and the car's loader were left unchanged. Confirm the real HMI host's load order and lifecycle before any deployment decision.
- Windows and Cygwin generated different packs. Host and QNX agreed for each identical input. The four frame hashes were `fcc0ed87 8cc59f49 aee80639 42ffce26` and `153e099e 37bb740c 9215c398 98e913db` respectively. Regenerate the host baseline for the actual pack under test.
