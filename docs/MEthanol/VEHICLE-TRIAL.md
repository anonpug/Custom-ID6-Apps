# First native vehicle trial — build and review handoff

This document is a checklist for preparing a controlled trial, not an installation procedure. No experimental payload should be installed. The first build must use the project's licensed QNX SDP 6.5 ARMv7 GCC 4.4.2 toolchain. The emulator binaries use test-only identifiers, synthetic peers and a different compiler; they must remain outside the installer.

## 1. Confirm build inputs and proposed identifiers

The target candidate is NBTevo_P18362I. The exact captured App/Core framework pair matches that eligible profile. The original installer must check the firmware and both hashes again on the current car. Do not infer compatibility from a similar firmware suffix or from one library.

Run these commands from `source/native`. The first reports all three independent build prerequisites without connecting to any car.

```sh
python tools/build_methanol.py --preflight --firmware NBTevo_P18362I
make -f Makefile.methanol check check-tester check-pack
python tests/test_upstream_ports.py
```

The local SDK setup and matching private files are described in [MEthanol development](../../source/native/MEthanol-DEVELOPMENT.md) and [upstream build instructions](../../source/docs/BUILD.md). Install Python pyelftools and Pillow. Use local licensed Arial fonts to regenerate the pack. Do not commit or share private BMW libraries, proprietary SDK files, fonts, captures, or credentials.

The proposed assignments in [the guarded header template](../../source/native/config/MEthanol-target.h.example) are:

| Use | Proposed value |
| --- | ---: |
| Collector UDP port | 42929 |
| Screen control UDP port | 42930 |
| Screen status UDP port | 42931 |
| Screen surface | 1318 |

These pass the current source collision checks against upstream main 2043ab9. The template intentionally refuses target compilation. A maintainer must check current upstream and the actual target's installed app allocations, ports and LayerManager inventory, reserve the slots, and create a private reviewed header before compiling. Keep optional forward-gear observation and sensor-derived nominal capacity disabled for the first trial.

## 2. Build on an authorized development host

Use QNX SDP 6.5 for all targets, not the x86-only edition. Ask the original app maintainer for a build using their licensed ARM toolchain if no suitable SDK is available. QNX's licensing contact is licensing@qnx.com; do not share license keys. The current experimental Clang/old linker and emulator results do not replace the compiler probe.

With the licensed compiler installed, private matching pair and reviewed absolute `ME_CONFIG_HEADER` configured, repeat preflight. If it passes, build:

```sh
python tools/build_methanol.py --firmware NBTevo_P18362I
python tools/build_methanol.py --firmware NBTevo_P18362I --check-linked \
  out/methanol-dev/libMEthanol.so out/methanol-dev/mboost-collector-qnx \
  out/methanol-dev/dash-screen-qnx
```

The second command needs the matching private runtime including libc.so.3. Both operations remain local. Preserve a build log and hashes of these three outputs and the generated XML/image/screen pack. Do not replace a shared worker or accent map in another app. The development build directory is not an installer.

## 3. Review and recovery before installer registration

Obtain a fresh snapshot with the original installer's Pull diagnostics feature. Check exact firmware and framework pair, absence of an active install lock, installation inventory, and any staged transactions. An old backup entry is not proof that a rollback works; do not delete it to clear a check. Check current display/port assignments with the maintainer. The [offline check](../../source/cmd/methanol-check/README.md) can summarize a saved report locally.

After the correct compiler build, have the maintainer verify real dispatcher startup, shutdown, loader dependency order, worker ownership/coexistence and camera/PDC handoff in a representative bench environment. Then implement and test installer/uninstaller staging via the original firmware/hash gates. Use app-owned files only, check backup and restoration in a disposable test setup, and demonstrate preservation of other installed apps. No bypass of original compatibility, recovery, or interlock checks.

## 4. First controlled on-car acceptance (after the above gates)

Keep the vehicle stationary, transmission in Park and parking brake engaged. Do not rely on the planner to determine a safe blend during this trial. Verify the app remains locked on missing, stale, or contradictory Park/speed evidence. Exercise rotary/OPTION/BACK and camera/PDC priority without driving. Observe live ethanol and fuel readings alongside the original MBoost and iDrive readings; investigate discrepancies before using calculated fuel quantities. Confirm manual tank capacity and actual pump composition independently.

Verify backing out stops the worker, saved preferences are bounded, and sleep/restart and uninstall restore the original dashboard and camera behavior. Stop immediately on a blank/frozen display, unexpected camera behavior or repeated HMI restarts. Use the tested recovery process; do not improvise on the head unit.

Keep a record of the exact builds, hashes, test results and unresolved issues. Do not publish a vehicle-ready package based on emulator results alone.
