# MEthanol — native ID6 development candidate

**Not installable yet.** This is a source contribution candidate for the fork of CalgonDD/Custom-ID6-Apps based on main `f13636246799e43c9ec53953ffeb14e5504ccb13`. The planner, offscreen dashboard and plugin descriptor passed [experimental QNX emulation checks](../../source/native/tests/qnx_methanol/README.md). The BMW dispatcher, actual display, vehicle signals, production build and installer remain unverified. Do not install or flash this package to a car. Source changes are confined to the fork's `feature/m-ethanol` branch.

## What is included
- `source/native/src/methanol_mix.*`: bounded blend calculation, unreachable range, invalid input handling.
- `methanol_state.*`: independent manual/live input modes, freshness, explicit pump/tank/ethanol confirmation, Park gating, full/partial/minimum fills, achievable range and explicit nearest-target selection, adjustable tolerance, session-only locked plan, three saved fuel profiles, three saved targets, bounded history and versioned checksummed preferences. Liters internally; US gallons or liters on screen. Capacity is unset on first launch: enter and confirm the nominal tank capacity manually, or explicitly accept a supported sensor-derived suggestion after checking the vehicle specification. No model-specific default or automatic VIN decoding.
- `methanol_ui.*`: display formatting and stale/unavailable status.
- `methanol_native.h` and `methanol.cpp`: native candidate using upstream collector, diagnostic worker, backoff, DashCtl, bounded datagram draining, native RHMI controls and deferred settings writes. Full-screen behavior depends on upstream DashCtl and correct vehicle CDS signals. Native compile and lifecycle validation are outstanding.
- `tools/make_methanol.py`, design XML, image archive: 1280×480 artwork, 5 presets + Custom, controller focus/selected outlines, native list preview and OPTION settings with coarse/fine tank adjustment. Generated XML is the design, not an installable full-screen pack. The upstream pack builder now generates an indexed development pack and a standalone hash-checked MTools accent map in `source/native/build-me/pack/plugin`. Never replace the shared map with this development file.
- Host tests, design previews and the standalone [browser tester](MEthanol-tester.html). The browser is a simulation, not the QNX renderer. No fuel-price or spending features.

## Advanced planner and OPTION menu

The main page keeps the existing three-panel layout and fixed E30/E40/E50/E60/E85 shortcuts. Custom opens the Plan page directly rather than the general OPTION menu. OPTION groups Plan, Fuel profiles, Vehicle and units, Sources and confirmation, Saved targets, Verify fill, Refueling history and Live data. Three custom target slots are available under Saved targets (they do not replace the five main shortcuts).

Minimum mode calculates the smallest addition that reaches the specified target band; an empty tank requires a chosen amount and a blend already within the band needs no addition. Smart Blend requires an explicit user action and never changes the target automatically. Locking stores estimated quantities, not actual fuel dispensed. History is limited to eight records. Verification requires user confirmation and, for live mode, at least three distinct fresh samples spanning ten seconds within one percentage point. Stability alone does not prove fuel mixing or rule out a tune override; verify measured fuel and only use a compatible blend. The graph stores at most twelve live samples while the app is active. Missing live values are shown as unavailable, with manual source selection; a definitive ECU capability probe is not yet implemented. Saved preferences migrate from the earlier format and invalid records fall back to defaults.

The offline browser simulator includes two-column navigation, four directional tilt shortcuts, remembered category focus, simulated MTools accents, a separate passenger calculator and automatic capacity estimation. Native tilt bindings remain unverified; standard rotary, push, OPTION and BACK navigation is the fallback. Merging the accent rules into the release map, combined M Apps integration, replacement of the five fixed main presets and definitive ECU capability detection remain follow-up work. Optional read-only Drive observation requires verified `ME_DRIVE_CDS_PAYLOAD`; without it, observation in Drive is disabled. All native edits, confirmations and locks require both Park and zero speed. See [controller navigation](CONTROLLER-NAVIGATION.md). No claim of vehicle testing is made.

## Head-unit and vehicle compatibility

Use the original installer's `source/installer-profiles.json` and exact framework-pair checks in `source/profiles.go`; do not fork the firmware list or accept capture-only or unknown framework pairs. At the current base the list has 26 named entries (25 installable entries and one capture-only entry), not 26 vehicle-tested MEthanol targets.

The shared renderer `screen_layer.h` fits the 1280x480 canvas to the actual iDrive layer without stretching, and the installer `display.go` now uses its aspect-preserving geometry rule for MEthanol's preset buttons. The original installer automatically recognizes 1280x480, 1440x540 and 800x480; additional supported manual panels are determined by its existing size/aspect checks. The native preview card uses the existing 549x484 reference and 379x334 scaled geometry. This does not claim all physical screens have been tested.

Head-unit firmware compatibility is separate from vehicle signal support. No live ethanol or fuel-level capability is assumed: unsupported values stay unavailable, manual inputs are available once the parked state is verified, and no tank capacity is assumed. Confirm that the vehicle can safely use the selected blend. Park/PDC behavior, optional forward-gear observation, sensor-derived capacity estimation and exact target CDS mapping still require validation across vehicles, and the installer must remain disabled until the native build and lifecycle tests pass.

## Host checks
From `source/native`:
```
make -f Makefile.methanol clean check
make -f Makefile.methanol check-tester check-pack
```
The host checks require C99, GNU C++98, Python 3 and Pillow. The dispatcher test uses the actual plugin handlers and simulated CDS, screen, worker and storage dependencies. The optional tester check needs Node.js. The optional pack check needs locally installed Arial and Arial Bold. It verifies the image index, rotary actions, model IDs, pack hash and selection/focus color rules. Generated packs contain local font glyphs and stay outside version control.

Host tests cover representative calculations, malformed input, timestamps, preference corruption and legacy migration, lock/reset, minimum fill, tolerance, Smart Blend, profile and history bounds, sample stabilization and verification, read-only Drive gating, capacity estimation/acceptance, and 100,000 deterministic reachable blends. Resource tests check all menu actions and the chart images against the native handler list. Regression checks reject pre-confirmations without fresh data and packets from prior Park sessions. The host suite also passed with address and undefined-behavior sanitizers. They do not test QNX ABI, actual sensor/gear values, renderer, install/uninstall, or camera handover.

## Remaining before vehicle testing / PR readiness

For a local Windows report, see [MEthanol trial check](../../source/cmd/methanol-check/README.md). It reads a saved diagnostic snapshot and counts local build files. It cannot connect to a vehicle, install an app, or remove one.

The native planner discards OBD and live ethanol confirmations after a 2.5-second gap in collector frames, even if the next reading has the same value. Manual inputs remain independent. The host tests cover interrupted preference writes and 1,000 focus and parking sensor interruptions. The [controller guide](CONTROLLER-NAVIGATION.md) also covers optional Bimmulator shortcuts in the HTML tester.
### Fuel and stationary checks

The collector uses the same ethanol channel as MBoost. Confirm the actual composition before planning because the active value can be overridden. Automatic fuel selection prefers fresh iDrive liters for up to 15 seconds. A zero, malformed, expired or over-capacity reading falls back to fresh OBD percentage times the configured capacity. A change in source or quantity requires tank confirmation again. Manual entry takes priority when selected.

The MEthanol worker requests transmission position and speed together at 500 ms intervals while the app has focus. Only a complete Park reply followed by zero speed authorizes editing. Status travels over a private pipe and expires 1.2 seconds after the check began. Losing authorization cancels pending edits and ends the current plan. An unknown gear never implies Drive. The real vehicle still needs to confirm these signals and their timing.

From `source/native`, run `make build/mboost-collector` then `python3 tests/test_methanol_park.py` for the loopback gateway checks.

The dispatcher test uses synthetic Park and speed evidence. A gear notification alone cannot authorize editing. Parking distance control status 1 blocks interaction. Status 2 clears that hold, subject to camera, focus and gear checks. Status 0 is also accepted for upstream compatibility. Unknown or malformed status stays blocked. This replay does not establish the timing of camera handoff or signal availability on other firmware.

1. Review exact upstream base and reserve unique collector/control/status UDP ports and screen surface; check all port collision tests. `methanol.cpp` deliberately fails compilation until `ME_COLLECTOR_PORT`, `ME_SCREEN_CONTROL_PORT`, `ME_SCREEN_STATUS_PORT`, and `ME_SCREEN_SURFACE` are defined. No guessed gear codes. Verify current Park and PDC signals and focus lifecycle on target; interaction must remain parked-only.
2. Verify MHD+ active ethanol is the measured fuel blend (not an override); verify PID 0x2F fuel level accuracy against actual refueling. Nominal capacity is an estimate and never a direction to top off after nozzle shutoff. Test actual fuel composition and only use blends supported by the tune and hardware.
3. Regenerate the isolated development pack with `python3 source/native/tools/make_methanol.py --pack` (requires upstream assets/tools and local fonts). Validate the pack with upstream tooling; validate scaling and rotary behavior on 1280×480 and additional resolutions. Do not ship fonts.
4. Follow the [private input checks and development build instructions](../../source/native/MEthanol-DEVELOPMENT.md#private-input-and-arm-compatibility-checks). The Python builder and shell entry point need Python 3 with pyelftools. The captured P18362I frameworks passed the profile and static ARM symbol checks. Target compilation still requires licensed QNX SDP 6.5, ARM GCC 4.4.2 and an absolute `ME_CONFIG_HEADER` containing the maintainer-reserved `ME_COLLECTOR_PORT`, `ME_SCREEN_CONTROL_PORT`, `ME_SCREEN_STATUS_PORT`, and nonzero `ME_SCREEN_SURFACE`. Verify shared lease and worker coexistence, controller behavior and target lifecycle before installer registration or recovery work.
5. Run native compilation, upstream host/regression suite, then a parked vehicle test with a recovery plan. Verify camera/PDC preemption, focus changes, stale/missing samples, sleep/resume, persistent settings, reboot, and prolonged stability. Review before submission to CalgonDD.

For the compiler preflight, guarded configuration proposal, and remaining recovery and trial checks, see [First native vehicle trial](VEHICLE-TRIAL.md). The proposal is not a reserved or installer-approved configuration.

## Contribution workflow
Keep all commits on `feature/m-ethanol`. Review the diff against main, run the host and upstream regression suites, and do not register the candidate in the installer until the target release gates have passed. No force pushes. No changes to upstream or main.

## Optional automatic capacity estimation

The published [BMW Car Data Service observations](https://bimmergestalt.github.io/BMWConnectedAnalysis/cds/) document `sensors.fuel` with a remaining-fuel `tanklevel` value in liters. This is not a direct nominal tank-capacity signal. MEthanol optionally pairs it with the existing OBD PID 0x2F percent reading. The estimator reuses both readings. Three recent distinct paired samples, 25–85% tank level, plausible values and agreement within 2 L are required; unsupported payloads, stale data and context changes fail closed. The suggested nominal capacity is rounded to liters and is only an estimate. It does not overwrite stored capacity without explicit acceptance while parked and unlocked. The user must check the vehicle specification and reconfirm tank/remaining fuel; a modified tank or mismatched sensor calibration can make the ratio inaccurate. Manual adjustment remains available regardless of detection success. Capacity estimation stays disabled unless `ME_ENABLE_CDS_CAPACITY=1` is defined in a reviewed target configuration after verifying the actual CDS payload, units, update cadence and OBD calibration. The browser simulator illustrates the feature using synthetic readings. Native QNX compilation and on-car validation remain outstanding.
