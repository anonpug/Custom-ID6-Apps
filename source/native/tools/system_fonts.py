"""Arial from the computer's own fonts folder (Arial is not shipped with this project).

`FONTS / "arialbd.ttf"` gives the installed file: C:/Windows/Fonts on Windows, or the macOS name under
/System/Library/Fonts/Supplemental (or /Library/Fonts) on a Mac. Linux builds can use installed Core Fonts or
place local Arial files in the ignored native/private/fonts directory."""
from pathlib import Path
import sys

WINDOWS = Path("C:/Windows/Fonts")
MAC_FOLDERS = (Path("/System/Library/Fonts/Supplemental"), Path("/Library/Fonts"))
MAC_NAMES = {"arial.ttf": "Arial.ttf", "arialbd.ttf": "Arial Bold.ttf", "ARIALNB.TTF": "Arial Narrow Bold.ttf"}


def font_paths(name):
    if sys.platform.startswith("linux"):
        for folder in (Path(__file__).resolve().parents[1] / "private" / "fonts",
                       Path.home() / ".local/share/fonts", Path("/usr/share/fonts/truetype/msttcorefonts")):
            yield folder / name
            yield folder / MAC_NAMES[name].replace(" ", "_")
    else:
        yield WINDOWS / name
        for folder in MAC_FOLDERS:
            yield folder / MAC_NAMES[name]


class _SystemFonts:
    def __truediv__(self, name):
        paths = list(font_paths(name))
        for path in paths:
            if path.is_file():
                return path
        raise FileNotFoundError(f"{name} missing. Searched {', '.join(map(str, paths))}")


FONTS = _SystemFonts()
