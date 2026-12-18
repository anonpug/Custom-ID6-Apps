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
    template = Path("config/MEthanol-target.h.example").read_text()
    assert "#error Review and reserve MEthanol ports and surface" in template
    proposal = dict(re.findall(r"^#define (ME_\w+) (\d+)$", template, re.M))
    assert set(proposal) == {"ME_COLLECTOR_PORT", "ME_SCREEN_CONTROL_PORT",
                             "ME_SCREEN_STATUS_PORT", "ME_SCREEN_SURFACE"}
    # Test the proposed assignments against the real compile-time host guards
    # without treating the template as an approved target config.
    source = fixture
    for name, value in proposal.items():
        source = re.sub(rf"#define {name} [0-9]+", f"#define {name} {value}", source)
        # Conservatively flag any reuse of these numeric literals by another native source.
        for path in Path("src").rglob("*"):
            if path.suffix not in {".h", ".c", ".cpp"} or path.name == "methanol.cpp":
                continue
            clean = re.sub(r"/\*.*?\*/|//[^\n]*", "", path.read_text(errors="ignore"), flags=re.S)
            if re.search(rf"\b{value}u?\b", clean):
                raise SystemExit(f"Review proposed {name}={value}: found in {path}")
    subprocess.run([*compiler, "-Itests", "-Itests/stubs", "-Isrc", "-E", "-x", "c++", "-"],
                   input=source, text=True, stdout=subprocess.DEVNULL, check=True)
    print("MEthanol port and surface collision checks passed (proposal not reserved)")


if __name__ == "__main__":
    main()
