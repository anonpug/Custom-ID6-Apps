# MEthanol development handoff for Codex

## Project and scope
Continue the native BMW NBT Evo ID6 ethanol blend planner in this fork, on `feature/m-ethanol`. Upstream is CalgonDD/Custom-ID6-Apps. Preserve main and upstream; never force push, merge, release or install to a vehicle without explicit owner approval. The owner wants an upstream-quality native app supporting the original installer's approved head units, not just the owner's 2017 340i xDrive. Keep the main dashboard glanceable and non-touch rotary navigation easy. No fuel-price or spending features.

## Start here
- Read root README MEthanol section, docs/MEthanol/README.md and docs/MEthanol/CONTROLLER-NAVIGATION.md.
- Last development checkpoint before this handoff: ec5344746ca7b169d089e3faf8f52904617fccb6. Main remains f13636246799e43c9ec53953ffeb14e5504ccb13.
- Browser simulation: docs/MEthanol/MEthanol-tester.html. Keep it usable offline and update it alongside UX changes.
- Native C logic: source/native/src/methanol_mix.*, methanol_state.*, methanol_ui.*; plugin and worker integration: methanol.cpp and methanol_native.h.
- Layout generator: source/native/tools/make_methanol.py; generated XML and artwork in source/native/plugin and tools/layouts.
- Run from source/native: `make -f Makefile.methanol clean check` (POSIX compiler, Python 3 and Pillow). Also run relevant upstream tests and display geometry checks. Previously reported portable tests passed; rerun and inspect actual results, not just documentation. QNX/vehicle behavior is untested.

## Priorities
1. Audit the existing candidate and reproduce tests; resolve actual defects before adding features. Check preferences migration, stale readings, context and focus loss, confirmation invalidation, worker lease and lifecycle, XML IDs/actions, and generated resources.
2. Verify full-screen pack generator against upstream APIs, compile using authorized QNX SDP 6.5 ARMv7 GCC 4.4.2 and matching private BMW App/Core framework libraries. See source/docs/BUILD.md and source/native/build-methanol.sh. Never commit proprietary frameworks, SDK, credentials or font files. Report missing prerequisites rather than fabricating a native build.
3. Complete rotary/two-column navigation and optional tilt shortcuts only with verified RHMI event semantics. Up/down on dashboard open Live Data/Plan; left/right switch category/options. Maintain rotary/press/OPTION/BACK fallback, remembered focus and camera/PDC priority. No global controller interception or guessed IDs.
4. Integrate MTools focus/selection accents through upstream hash-checked artwork mapping; preserve gauge and warning colors. Combined M Apps integration is a later step.
5. Keep live Drive observation opt-in, read-only and tied to verified forward gear. All native plan edits, confirmations and locking require verified Park. Preserve manual fallback and optional capacity estimator; no inferred or automatic override of nominal tank capacity. Validate sensors.fuel units and pairing with OBD fuel percent before enabling. No guessed signal codes, unsafe bypasses or ECU writes.
6. Only after verified target compilation, lifecycle tests and maintainer review, implement installer/uninstaller staging and recovery using original firmware/hash gates. Preserve existing applications. Do not claim every firmware is tested.

## Deliverables
Keep source, tests, README, screenshots (label simulations) and tester aligned. Report exact commands/results, unresolved blockers and changed files. Use small reviewable commits on the feature branch. No need to recreate the app from scratch.
