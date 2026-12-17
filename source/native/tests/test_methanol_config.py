"""Reject conflicting development headers before linking any QNX binaries."""
from pathlib import Path
import re
import subprocess
import sys


def main():
    fixture = Path("tests/test_methanol_plugin.cpp").read_text()
    compiler = sys.argv[1:] or ["c++"]
    for name, value, reason in (
        ("COLLECTOR_PORT", 42861, "port conflicts"),
        ("SCREEN_STATUS_PORT", 42920, "port conflicts"),
        ("SCREEN_CONTROL_PORT", 42879, "port conflicts"),
        ("SCREEN_CONTROL_PORT", 61003, "ports must be distinct"),
        ("SCREEN_SURFACE", 1304, "surface conflicts"),
        ("SCREEN_SURFACE", 256, "surface conflicts"),
    ):
        source = re.sub(rf"#define ME_{name} [0-9]+", f"#define ME_{name} {value}", fixture)
        result = subprocess.run([*compiler, "-Itests", "-Itests/stubs", "-Isrc", "-E", "-x", "c++", "-"],
                                input=source, text=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if not result.returncode or reason not in result.stderr:
            raise SystemExit(f"Expected {reason} for {name}={value}\n{result.stderr}")
    print("MEthanol port and surface collision checks passed")


if __name__ == "__main__":
    main()
