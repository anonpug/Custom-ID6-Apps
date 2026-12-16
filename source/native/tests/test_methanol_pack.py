"""Validate the optional full-screen build with local fonts and upstream tools."""
import hashlib
import re
import subprocess
import sys
import unittest
from pathlib import Path
from xml.etree import ElementTree as ET

NATIVE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(NATIVE / "tools"))
import make_accent_maps as accents
import pack_index


class Pack(unittest.TestCase):
    def test_build(self):
        subprocess.run([sys.executable, "tools/make_methanol.py", "--pack"], cwd=NATIVE, check=True)
        root = NATIVE / "build-me/pack"
        plugin = root / "plugin"
        design = ET.parse(NATIVE / "tools/layouts/MEthanol.xml")
        output = ET.parse(plugin / "MEthanol.xml")
        path = "./pluginApp/hmiStates/hmiState[@id='100']/components"
        self.assertEqual([b.attrib for b in design.find(path).findall("button")],
                         [b.attrib for b in output.find(path).findall("button")])
        self.assertEqual(len(output.find(path).findall("image")), 1)
        self.assertFalse(output.find(path).findall("label"))
        for folder in (NATIVE, root):
            header = (folder / "src/dash_models_MEthanol.h").read_text()
            models = set(map(int, re.search(r"kDashModels.*?\{([^}]+)", header)[1].split(",")))
            self.assertEqual(models, {int(e.get("model")) for e in design.find(path) if e.get("model")})
        data = (plugin / "MEthanol_screen.pak").read_bytes()
        self.assertEqual(pack_index.with_index(data), data)
        mapping = (plugin / "accent-apps.map").read_text()
        self.assertIn("file MEthanol MEthanol_screen.pak " + hashlib.sha256(data).hexdigest(), mapping)
        rules = accents.parse_map(mapping)
        self.assertEqual({(key[2], rule[0]) for key, rule in rules.items()},
                         {("56101", "g"), ("56102", "r")})
        images = accents.pak_images(data)
        self.assertTrue(set(range(56000, 56044)) <= images.keys())
        for (_, _, key), (kind, points) in rules.items():
            pixels = images[int(key)][4]
            self.assertTrue(any(accents.rule(c, kind, accents.target("C5B5FF")) != c
                                for pos, c in pixels.items() if points is None or pos in points))


if __name__ == "__main__":
    unittest.main()
