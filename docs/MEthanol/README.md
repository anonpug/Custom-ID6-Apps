# MEthanol — native ID6 development candidate

**Not installable yet.** This is a source contribution candidate for the fork of CalgonDD/Custom-ID6-Apps based on main `f13636246799e43c9ec53953ffeb14e5504ccb13`. The portable calculation/state/UI formatting code has passed host tests; the BMW PluginApp, screen pack, target build and installer are not validated. Do not install or flash this package to a car. This contribution is intended only for feature/m-ethanol. GitHub integration writes returned HTTP 403; the patch can be applied from an authenticated local checkout.

## What is included
- `source/native/src/methanol_mix.*`: bounded blend calculation, unreachable range, invalid input handling.
- `methanol_state.*`: independent manual/live input modes, freshness, explicit pump/tank/ethanol confirmation, Park gating, full/partial fills, session-only locked plan and checksummed preferences. Liters internally; US gallons or liters on screen. Capacity default 59.81 L (~15.8 US gal); confirm or edit, not automatic VIN-based detection.
- `methanol_ui.*`: display formatting and stale/unavailable status.
- `methanol_native.h` and `methanol.cpp`: native candidate using upstream collector, diagnostic worker, backoff, DashCtl, bounded datagram draining, native RHMI controls and deferred settings writes. Full-screen behavior depends on upstream DashCtl and correct vehicle CDS signals. Native compile and lifecycle validation are outstanding.
- `tools/make_methanol.py`, design XML, image archive: 1280×480 artwork, 5 presets + Custom, controller focus/selected outlines and OPTION settings. Generated XML is the design, not an installable full-screen pack. The generator `--pack` integrates with upstream pack builder, but has not been exercised in the complete checkout.
- Host tests and design previews; `STARTER-NOTES.md` is historical background, not current implementation status.

## Host checks
From `source/native`:
```
make -f Makefile.methanol test
python3 tests/test_methanol_resources.py
```
Resource test requires Pillow. Host tests cover representative calculations, malformed input, timestamps, preference corruption, lock/reset, and 100,000 deterministic reachable blends. They do not test QNX ABI, actual sensor/gear values, renderer, install/uninstall, or camera handover.

## Remaining before vehicle testing / PR readiness
1. Review exact upstream base and reserve unique collector/control/status UDP ports and screen surface; check all port collision tests. `methanol.cpp` deliberately fails compilation until `ME_COLLECTOR_PORT`, `ME_SCREEN_CONTROL_PORT`, `ME_SCREEN_STATUS_PORT`, `ME_SCREEN_SURFACE`, and verified `ME_PARK_CDS_PAYLOAD` are defined. No guessed gear codes. Verify current Park and PDC signals and focus lifecycle on target; interaction must remain parked-only.
2. Verify MHD+ active ethanol is the measured fuel blend (not an override); verify PID 0x2F fuel level accuracy against actual refueling. Nominal capacity is an estimate and never a direction to top off after nozzle shutoff. Test actual fuel composition and only use blends supported by the tune and hardware.
3. Generate pack in upstream checkout: `python3 source/native/tools/make_methanol.py --pack` (requires upstream assets/tools and local fonts). Validate the pack with upstream tooling; validate scaling and rotary behavior on 1280×480 and additional resolutions. Do not ship fonts.
4. Add native QNX build/staging target, firmware checks, installer registration and uninstall/recovery; reuse licensed QNX 6.5 ARM toolchain and matching BMW libraries. Do not bypass firmware or recovery checks. Validate shared lease and worker coexistence with other apps.
5. Run native compilation, upstream host/regression suite, then a parked vehicle test with a recovery plan. Verify camera/PDC preemption, focus changes, stale/missing samples, sleep/resume, persistent settings, reboot, and prolonged stability. Review before submission to CalgonDD.

## Import without changing main
Use a clean checkout of feature/m-ethanol and apply the contribution patch with git apply --check followed by git apply --index. Inspect the staged diff before committing. Push only feature/m-ethanol; no force push.
