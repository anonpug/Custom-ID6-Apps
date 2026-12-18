"""Validate one isolated boot, including process teardown after the last test message."""
import argparse
from pathlib import Path
import re


def validate(log, host_frames):
    start, end = "@@QNXRUN-START@@", "@@QNXRUN-END@@"
    if log.count(start) != 1 or log.count(end) != 1 or log.index(start) >= log.index(end):
        raise ValueError("Expected exactly one complete QNX run")
    if re.search(r"terminated SIG[A-Z]+|Kernel panic", log):
        raise ValueError("Guest fault, even if the last loader cycle completed")
    run = log.split(start)[1].split(end)[0]
    for name in ("mecollect", "mescreen", "memix", "meproperties", "mestate", "meadvanced",
                 "merender", "menative", "base", "reference", "meprobe"):
        # The no-argument screen worker must reject missing surface and port settings.
        expected = "64" if name == "mescreen" else "0"
        statuses = re.findall(r"Process \d+ \(" + name + r"\) exited status=(\d+)\.", run)
        if statuses != [expected]:
            raise ValueError(f"{name}: expected one exit {expected}, got {statuses}")
    if run.count("MEthanol private Park pipe and expiry passed") != 1:
        raise ValueError("Missing private Park status check")
    if run.count("MEthanol worker recovery passed") != 1:
        raise ValueError("Missing worker recovery check")
    for app in ("MBoost", "MEthanol"):
        if re.findall(app + r" loader cycle (\d+) passed", run) != ["1", "2", "3"]:
            raise ValueError(f"Incomplete {app} loader check")
    if "100,000 deterministic reachable blend cases passed" not in run or "DEMO / NO VEHICLE CONNECTION" not in run:
        raise ValueError("Missing blend or demo output")
    pattern = r"MEthanol frame hashes(?: [0-9a-f]{8}){4}"
    if not re.fullmatch(pattern, host_frames) or re.findall(pattern, run) != [host_frames]:
        raise ValueError("Host and QNX frame hashes differ or are missing")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("serial", type=Path)
    parser.add_argument("host_frames", type=Path)
    args = parser.parse_args()
    try:
        validate(args.serial.read_text(encoding="utf-8", errors="replace"),
                 args.host_frames.read_text(encoding="ascii").strip())
    except ValueError as error:
        raise SystemExit(str(error)) from error
    print("QNX emulator checks passed, including loader process exits and four offscreen frames.")
