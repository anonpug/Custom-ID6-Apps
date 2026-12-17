"""Rebuild the combined public accent map in memory after check-pack."""
import argparse
from pathlib import Path
import sys

NATIVE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(NATIVE / "tools"))
import make_accent_maps as accents


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--release-plugin", type=Path, help="Matching public image archives missing from plugin/")
    args = cli.parse_args()
    public = NATIVE / "plugin"
    candidate = NATIVE / "build-me/pack/plugin"
    original = (public / "accent-apps.map").read_text(encoding="ascii")
    extra = (candidate / "accent-apps.map").read_text(encoding="ascii")

    def load(app, kind):
        name = accents.file_name(app, kind)
        path = (candidate if app == "MEthanol" else public) / name
        if app != "MEthanol" and not path.is_file() and args.release_plugin:
            path = args.release_plugin / name
        return path.read_bytes()

    def hashes(text):
        return sorted(line for line in text.splitlines() if line.startswith("file "))

    pictures = accents.PICS + [("MEthanol", "pak", 56101, "g", 56100),
                               ("MEthanol", "pak", 56102, "r", None)]
    combined, _ = accents.build_map(pictures, load)
    before, added = accents.parse_map(original), accents.parse_map(extra)
    if before.keys() & added.keys() or accents.parse_map(combined) != {**before, **added}:
        raise SystemExit("Unexpected change to combined picture rules")
    if hashes(combined) != sorted(hashes(original) + hashes(extra)):
        raise SystemExit("Combined map does not preserve the public and candidate hashes")
    print(f"MTools accent check passed with {len(before)} existing and {len(added)} new rules")


if __name__ == "__main__":
    main()
