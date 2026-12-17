# MEthanol controller navigation

The two-column OPTION prototype in [MEthanol-tester.html](MEthanol-tester.html) keeps the main fuel dashboard unchanged.

- Dashboard tilt up: open Live data; tilt down: open Refueling plan. These are navigation only, not a fuel change or confirmation.
- OPTION: open categories on the left, with the selected category's options on the right.
- Rotate in categories: change the highlighted category and preview its options, without applying any settings.
- Tilt right or push in categories: enter options. Restore the last available option in that category.
- Rotate in options: move between enabled controls; on read-only pages scroll the contents.
- Push in options: activate only the highlighted control.
- Tilt left or BACK: return to categories without applying a value. BACK from categories returns to the dashboard.
- Custom: enter Plan options directly. All features must remain accessible with rotation, push, OPTION and BACK if a particular controller does not provide directional events.
- Use the MTools accent for focus, with distinct signal and warning colors. No additional diagnostic polling.

The HTML prototype maps Left/Right to horizontal tilt, Shift+Up/Down to vertical tilt and Up/Down to rotation. Separate on-screen tilt controls are provided. It was exercised in Chromium with network disabled at 1280x780, 832x384 and 384x832 browser viewports, including focus restoration, push, BACK and simulated accent selection.

## Rotary focus and interruptions

For the [Bimmulator controller layout](https://github.com/agent00jackson/bimmulator#controls-and-logs), enable **Bimmulator controls** in the offline tester. The default shortcuts return when you clear the checkbox.

| Input | Action |
| --- | --- |
| Page Up / Page Down or wheel over the display | Rotate |
| Arrow keys | Tilt |
| Enter or Space | Select |
| Escape or Backspace | Back |
| O | OPTION |

Try Down from the dashboard, Left to return to categories, Page Down to preview the next category, and Space to enter it. Back twice returns to the dashboard. Confirm the target stays unchanged. Up from the dashboard opens Live data. Simulate PDC while rotating and check that the knob stays in place until PDC clears.

The tester maps local input only. It needs no firmware or emulator connection. Bimmulator itself requires separate X20511I firmware and a supported host. A successful browser test cannot establish native directional event IDs or plugin compatibility.

Native input belongs to one focused, visible page. A focus handoff cancels its pending presses. A late hide or focus-out from the previous page leaves the new page's queue intact. The dashboard draws the target and knob as separate outer and inner outlines. Verify both on a matching target before release.

In the offline tester, holding Enter, Escape or OPTION no longer repeats a press. Rotation still repeats. The tester keeps focus on the same action when earlier controls become disabled and restores the dashboard position after camera priority ends.

In Sources, confirm the measured ethanol value and estimated tank level after checking them. A different whole ethanol percentage or a changed live tank percentage requires a fresh confirmation. The native app processes incoming samples before a queued lock. If a reading changes during a confirmation press, check the displayed reading and press again.

## Native implementation gate

The upstream public SDK (`source/native/sdk/bmw_list.h`) documents visibility and focus events, but does not document a directional-controller event or payload. Do not guess an RHMI event ID or intercept global input. The current native app keeps the normal OPTION/action navigation. Validate directional delivery on supported firmware and the actual controller first, then bind left/right only while settings has focus and up/down only while the dashboard has focus, using the existing Park/PDC/context guards. Do not change fuel settings on a tilt event. Ensure one focus owner, skip disabled controls, restore per-category focus, and preserve rotary/push/BACK navigation as a fallback. Test camera/PDC and focus loss before enabling any native shortcut.

## Drive observation and passenger preparation

The portable state machine distinguishes observation from editing. A reviewed target configuration may optionally define `ME_DRIVE_CDS_PAYLOAD` as the exact verified forward-gear CDS payload. Without it, native Drive observation is disabled. Do not use a guessed code or a catch-all for not-Park, neutral, reverse or unknown gear. Confirm PDC and graphical context preemption, live sample freshness, diagnostic lease coexistence and the actual gear payload before enabling. The native candidate limits Drive observation to the focused dashboard and Live Data page; context changes stop observation until a new visibility/focus event. Leaving Park discards the locked session and manual confirmations. All edits, confirmation, history mutation, verification and locking continue to require verified Park. The shared controller cannot identify a passenger independently.

The browser tester simulates forward gear by unchecking Park. It also includes an independent offline passenger calculator with explicit manual values, which does not communicate with the car or modify the native plan. Reconfirm actual tank level and measured ethanol when parked. The four directional shortcuts remain a browser prototype pending native RHMI directional-event capture and validation.
