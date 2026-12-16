# MEthanol — development candidate

Native ID6 ethanol blend planner for 1280×480 displays. This is a development branch, not an installable release.

Design: read-only MHD+ active ethanol and OBD fuel level, independent manual fallbacks, target presets/custom blend, full/partial fill, editable measured pump composition and tank capacity, liters/US gallons, persistent preferences and an explicitly locked pre-refueling plan. Active ethanol may not equal sensor ethanol if overridden. Nominal capacity is an estimate; never top off after nozzle shutoff. Use only blends supported by the tune and fuel system.

Release gates: host tests, native QNX compile/link with matching BMW ABI, collision-free port/surface allocation, verified Park/CDS mapping, rotary controller and camera/PDC preemption tests, actual sensor verification, and installer/uninstaller/recovery validation. No vehicle writes or safety interlock bypasses.
