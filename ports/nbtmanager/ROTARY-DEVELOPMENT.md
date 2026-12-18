# Rotary planner and read-only validation checkpoint

**Development-only. Do not install.** No production signing key, installer registration, or vehicle changes.

`template.patch` contains the ARM-locked readiness proof and a separate desktop-only rotary planner. Use the pinned template and SDK from [README.md](README.md), apply the patch to the template, and copy the two unchanged `methanol_mix` source files into `src/core/`. The ARM build rejects `ME_HOST_PREVIEW` at compile time and has no editable UI. The optional desktop preview uses synthetic inputs and is not for fuel decisions.

Verified:
- Four upstream C suites passed, including 100,000 reachable blends.
- Planner interaction model compiled and passed confirm/cancel, bounds, invalid volume, no-room, and unreachable-target tests. Desktop display syntax was checked, not live X11 rendering.
- The actual locked module built for ARM EABI5 and passed SDK ABI 1.1 checking. NBT Manager 0.32.4 verified a throwaway-key package with app ID `methanol`, bridge 1.7, and runner. Wrong app ID, wrong compatibility, and missing runner were rejected. This is off-car evidence only; no release package is included.
- The separate [observer](observer/README.md) metadata tests and SDK adapter syntax check passed. It has no way to unlock the planner, contains no diagnostic control, and does not prove signal validity or freshness on a car.

Before a working installation, establish Manager and runner compatibility on the exact vehicle and verify fresh Park and zero speed, camera/warning priority and focus loss, and recovery. Keep production locked on uncertainty. Do not replace or alter the existing ID6 installation for this development build.
