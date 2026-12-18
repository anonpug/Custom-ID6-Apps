# MEthanol for NBT Manager (development only)

This is the independent NBTFoundry app path, isolated from the original CalgonDD plugin and installer. Nothing on this branch is approved to install. The first ARM module renders a locked development screen and links a synthetic planner self-check. It is not a working in-car planner.

## Reproduce the first ARM build

- MEthanol portable core: this repository, commit `f4be9163c3256dd62eccd03271a6e696d3642e3e`.
- NBTFoundry/template: `e9cb3a7701e6887f7905c04db12d732916026c4f`.
- NBTFoundry/sdk: `0ea6d572efcde40a8f32a22d41b224fd50cd980b` (with pinned submodules), toolchain 1.3.0.
- In the separate official template checkout, apply `template.patch`; copy `source/native/src/methanol_mix.c` and `source/native/src/methanol_mix.h` from the pinned MEthanol source into the template's `src/core/`. Use the SDK's documented `make toolchain`, then template `make module` with `NBT_SDK_DIR` set to the SDK checkout. Keep the MPL-2.0 template license and the MIT core notice.
- The SDK accepted the ARM EABI5 module as ABI 1.1. The independent host mix, state, properties (100,000 cases), and advanced suites passed. Neither the module's startup self-check nor its screen lifecycle was run on a vehicle.

## Remaining release gates

1. Implement and test the rotary manual-entry UI with mocks restricted to desktop tests.
2. Verify the exact NBT Manager release, package identity, ABI, declared capabilities, test signature verification, and rollback. No private SDK, BMW capture, or signing key belongs in this branch.
3. Confirm fresh, independently verified Park and zero speed on the exact P18362I firmware, with immediate relock on missing/ambiguous inputs or loss of focus. Verify the camera and parking/warning displays take priority. No guessed signals or on-car debug override. The target remains locked until these checks are established.
4. Run a controlled parked acceptance test and document recovery before preparing a user-signed install candidate. Leave the original installer, upstream, and feature/m-ethanol unchanged.
