# MEthanol controller navigation

The two-column OPTION prototype in [MEthanol-tester.html](MEthanol-tester.html) keeps the main fuel dashboard unchanged.

- OPTION: open categories on the left, with the selected category's options on the right.
- Rotate in categories: change the highlighted category and preview its options, without applying any settings.
- Tilt right or push in categories: enter options. Restore the last available option in that category.
- Rotate in options: move between enabled controls; on read-only pages scroll the contents.
- Push in options: activate only the highlighted control.
- Tilt left or BACK: return to categories without applying a value. BACK from categories returns to the dashboard.
- Custom: enter Plan options directly. All features must remain accessible with rotation, push, OPTION and BACK if a particular controller does not provide directional events.
- Use the MTools accent for focus, with distinct signal and warning colors. No additional diagnostic polling.

The HTML prototype maps Left/Right to tilt and Up/Down to rotation. It was exercised in Chromium with network disabled at 1280x780, 832x384 and 384x832 browser viewports, including focus restoration, push, BACK and simulated accent selection.

## Native implementation gate

The upstream public SDK (`source/native/sdk/bmw_list.h`) documents visibility and focus events, but does not document a directional-controller event or payload. Do not guess an RHMI event ID or intercept global input. The current native app keeps the normal OPTION/action navigation. Validate directional delivery on supported firmware and the actual controller first, then bind left/right only while the settings page has focus and use the existing Park/PDC/context guards. Do not change fuel settings on a tilt event. Ensure one focus owner, skip disabled controls, restore per-category focus, and preserve rotary/push/BACK navigation as a fallback. Test camera/PDC and focus loss before enabling any native shortcut.
