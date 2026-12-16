# MEthanol ID6 layout proposal

Reference viewport: 1280 × 480, full-screen, 8.8-inch NBT Evo. The design takes inspiration from MTemps (segmented gauge), MBoost (graphite panels), and MHDLive (cyan focus). Original artwork; use upstream assets and actual native fonts when integrating. The browser prototype and its PNG/SVG exports are not QNX binaries.

## Main screen
- Header: y=0–54. Three panels x=36–420, 435–830, 845–1244; y=60–360.
- Current blend and estimated remaining volume; target blend and fuel assumptions; flex-fuel and gasoline quantities, respectively.
- Preset row y=374–422: E30, E40, E50, E60, E85, Custom. Focus cyan, selected target amber. Turn to select, push to activate. Custom opens target editing.
- Footer y=435–480: estimated blend or feasibility warning; OPTION hint.
- OPTION opens a two-column settings page. Turn to focus, push to edit, turn to adjust, push to confirm, BACK exits. Include tank capacity, volume, source, target, both fuel compositions, units, and fill amount.

## Native implementation requirements
- Use collector readings with age/validity checks, distinguish MHD active blend from confirmed physical ethanol content; manual fallback for both. Never silently substitute zero or demo values. Suppress quantities when input is invalid, stale, unknown or target is infeasible. Default to conservative fill amount when calibrated capacity is uncertain; do not encourage topping off. Display estimate and round amounts appropriately.
- Persist preferences only on explicit confirmation. Live values remain live. Capture a pre-refueling snapshot for a fixed plan; reset explicitly after refueling, and do not treat a lagging sensor as a verified new blend.
- Follow the repository's lifecycle, diagnostics lease, native drawing, focus and OPTION plumbing. Yield immediately for PDC/reverse and other screens. Restrict interactive refueling settings to parked use; this preview has no vehicle integration. Validate layout and controller operation on real hardware before upstream submission.

Prototype uses sample data only and does not communicate with any vehicle. Browser controls simulate rotary input; arrow keys, Enter, O and Escape also work. The core source in the parent directory remains the initial portable calculation engine.
