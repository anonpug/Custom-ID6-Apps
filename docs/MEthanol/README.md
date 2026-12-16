# MEthanol — native ID6 development candidate

**Not installable yet.** This is a source contribution candidate for the fork of CalgonDD/Custom-ID6-Apps based on main `f13636246799e43c9ec53953ffeb14e5504ccb13`. The portable calculation/state/UI formatting code has passed host tests; the BMW PluginApp, screen pack, target build and installer are not validated. Do not install or flash this package to a car. This contribution is intended only for feature/m-ethanol. Source changes are committed on the fork's feature branch.

## What is included
- `source/native/src/methanol_mix.*`: bounded blend calculation, unreachable range, invalid input handling.
- `methanol_state.*`: independent manual/live input modes, freshness, explicit pump/tank/ethanol confirmation, Park gating, full/partial/minimum fills, achievable range and explicit nearest-target selection, adjustable tolerance, session-only locked plan, three saved fuel profiles, three saved targets, bounded history and versioned checksummed preferences. Liters internally; US gallons or liters on screen. Capacity is unset on first launch: each owner must enter and confirm the vehicle's actual tank capacity. No model-specific assumption or automatic VIN-based detection.
- `methanol_ui.*`: display formatting and stale/unavailable status.
- `methanol_native.h` and `methanol.cpp`: native candidate using upstream collector, diagnostic worker, backoff, DashCtl, bounded datagram draining, native RHMI controls and deferred settings writes. Full-screen behavior depends on upstream DashCtl and correct vehicle CDS signals. Native compile and lifecycle validation are outstanding.
- `tools/make_methanol.py`, design XML, image archive: 1280×480 artwork, 5 presets + Custom, controller focus/selected outlines, native list preview and OPTION settings with coarse/fine tank adjustment. Generated XML is the design, not an installable full-screen pack. The generator `--pack` integrates with upstream pack builder, but has not been exercised in the complete checkout.
- Host tests, design previews and the standalone [browser tester](MEthanol-tester.html). The browser is a simulation, not the QNX renderer. No fuel-price or spending features.

## Advanced planner and OPTION menu

The main page keeps the existing three-panel layout and fixed E30/E40/E50/E60/E85 shortcuts. OPTION groups Plan, Fuel profiles, Vehicle and units, Sources and confirmation, Saved targets, Verify fill, Refueling history and Live data. Three custom target slots are available under Saved targets (they do not replace the five main shortcuts).

Minimum mode calculates the smallest addition that reaches the specified target band; an empty tank requires a chosen amount and a blend already within the band needs no addition. Smart Blend requires an explicit user action and never changes the target automatically. Locking stores estimated quantities, not actual fuel dispensed. History is limited to eight records. Verification requires user confirmation and, for live mode, at least three distinct fresh samples spanning ten seconds within one percentage point. Stability alone does not prove fuel mixing or rule out a tune override; verify measured fuel and only use a compatible blend. The graph stores at most twelve live samples while the app is active. Missing live values are shown as unavailable, with manual source selection; a definitive ECU capability probe is not yet implemented. Saved preferences migrate from the earlier format and invalid records fall back to defaults.

The browser simulator includes theme previews. Actual MTools accent-map support, combined M Apps integration, replacing the five fixed main presets, and target-native capability detection remain follow-up work. No claim of vehicle testing is made.

## Head-unit and vehicle compatibility

Use the original installer's `source/installer-profiles.json` and exact framework-pair checks in `source/profiles.go`; do not fork the firmware list or accept capture-only or unknown framework pairs. At the current base the list has 26 named entries (25 installable entries and one capture-only entry), not 26 vehicle-tested MEthanol targets.

The shared renderer `screen_layer.h` fits the 1280x480 canvas to the actual iDrive layer without stretching, and the installer `display.go` now uses its aspect-preserving geometry rule for MEthanol's preset buttons. The original installer automatically recognizes 1280x480, 1440x540 and 800x480; additional supported manual panels are determined by its existing size/aspect checks. The native preview card uses the existing 549x484 reference and 379x334 scaled geometry. This does not claim all physical screens have been tested.

Head-unit firmware compatibility is separate from vehicle signal support. No live ethanol or fuel-level capability is assumed: unsupported values stay unavailable, manual inputs are available once the parked state is verified, and no tank capacity is assumed. Confirm that the vehicle can safely use the selected blend. Park/PDC behavior and exact target CDS mapping still require validation across vehicles, and the installer must remain disabled until the native build and lifecycle tests pass.

## Host checks
From `source/native`:
```
make -f Makefile.methanol clean check
```
Resource test requires Pillow. Host tests cover representative calculations, malformed input, timestamps, preference corruption and legacy migration, lock/reset, minimum fill, tolerance, Smart Blend, profile and history bounds, sample stabilization and verification, and 100,000 deterministic reachable blends. Resource tests check all menu actions and the chart images against the native handler list. Regression checks reject pre-confirmations without fresh data and packets from prior Park sessions. The host suite also passed with address and undefined-behavior sanitizers. They do not test QNX ABI, actual sensor/gear values, renderer, install/uninstall, or camera handover.

## Remaining before vehicle testing / PR readiness
1. Review exact upstream base and reserve unique collector/control/status UDP ports and screen surface; check all port collision tests. `methanol.cpp` deliberately fails compilation until `ME_COLLECTOR_PORT`, `ME_SCREEN_CONTROL_PORT`, `ME_SCREEN_STATUS_PORT`, `ME_SCREEN_SURFACE`, and verified `ME_PARK_CDS_PAYLOAD` are defined. No guessed gear codes. Verify current Park and PDC signals and focus lifecycle on target; interaction must remain parked-only.
2. Verify MHD+ active ethanol is the measured fuel blend (not an override); verify PID 0x2F fuel level accuracy against actual refueling. Nominal capacity is an estimate and never a direction to top off after nozzle shutoff. Test actual fuel composition and only use blends supported by the tune and hardware.
3. Generate pack in upstream checkout: `python3 source/native/tools/make_methanol.py --pack` (requires upstream assets/tools and local fonts). Validate the pack with upstream tooling; validate scaling and rotary behavior on 1280×480 and additional resolutions. Do not ship fonts.
4. The separate `source/native/build-methanol.sh` development build entry point uses the upstream QNX 6.5 ARM toolchain and matching BMW libraries; it has passed shell syntax and missing-configuration checks only, not target compilation. Provide an absolute `ME_CONFIG_HEADER` containing the maintainer-reserved `ME_COLLECTOR_PORT`, `ME_SCREEN_CONTROL_PORT`, `ME_SCREEN_STATUS_PORT`, `ME_SCREEN_SURFACE`, and the exact verified `ME_PARK_CDS_PAYLOAD` C string. Run `ME_CONFIG_HEADER=/absolute/path/to/reviewed-config.h sh build-methanol.sh` from `source/native` only after review. No values are guessed or provided as defaults. Outputs are isolated in `out/methanol-dev`. Add firmware checks, installer registration and uninstall/recovery only after target validation. Do not bypass firmware or recovery checks. Validate shared lease and worker coexistence with other apps.
5. Run native compilation, upstream host/regression suite, then a parked vehicle test with a recovery plan. Verify camera/PDC preemption, focus changes, stale/missing samples, sleep/resume, persistent settings, reboot, and prolonged stability. Review before submission to CalgonDD.

## Contribution workflow
Keep all commits on `feature/m-ethanol`. Review the diff against main, run the host and upstream regression suites, and do not register the candidate in the installer until the target release gates have passed. No force pushes. No changes to upstream or main.
