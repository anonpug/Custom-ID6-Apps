"""Development build checks without an SDK or private libraries. Requires pyelftools."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build_methanol as builder


class BuildTests(unittest.TestCase):
    def test_profiles_require_an_eligible_pair(self):
        profiles = {"a": {"app": "1", "core": "2"},
                    "b": {"app": "3", "core": "4", "capture_only": True}}
        self.assertEqual(builder.match_profiles(profiles, "1", "2"), ["a"])
        self.assertEqual(builder.match_profiles(profiles, "1", "4"), [])
        self.assertEqual(builder.match_profiles(profiles, "3", "4"), [])

    def test_plugin_requires_descriptor_and_resolved_imports(self):
        symbol = "_ZN3bmw9PluginApp15getCapabilitiesERKSs"
        with patch.object(builder, "inspect") as inspect:
            for imports, definitions in ((set(), {"pluginAppInfo"}), ({symbol}, set())):
                inspect.return_value = imports, definitions
                with self.assertRaisesRegex(ValueError, "pluginAppInfo"):
                    builder.check_plugin(Path("test.o"), {symbol}, relocatable=True)
            inspect.return_value = {symbol}, {"pluginAppInfo"}
            with self.assertRaisesRegex(ValueError, "Unresolved BMW"):
                builder.check_plugin(Path("test.o"), set(), relocatable=True)
            builder.check_plugin(Path("test.o"), {symbol}, relocatable=True)

    def test_failed_link_preserves_previous_outputs_and_removes_private_inputs(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve() / "project with spaces"
            private = root / "private inputs"
            private.mkdir(parents=True)
            for name in (*builder.FRAMEWORKS, *builder.RUNTIME.values()):
                (private / name).write_bytes(b"fixture")
            out = root / "out/methanol-dev"
            out.mkdir(parents=True)
            (out / builder.PLUGIN).write_bytes(b"previous")
            before = Path.cwd()
            try:
                os.chdir(root)
                with patch.object(builder, "ROOT", root), patch.object(builder.subprocess, "run") as run:
                    run.side_effect = [None] * 4 + [subprocess.CalledProcessError(1, "qcc")]
                    with self.assertRaises(subprocess.CalledProcessError):
                        builder.build("qcc", private / "config.h", private, private, True, set())
                    command = run.call_args.args[0]
                    self.assertIn("-V4.4.2,gcc_ntoarmv7le_gpp", command)
                    for name in builder.FRAMEWORKS:
                        arg, = [item for item in command if item.endswith("/" + name)]
                        self.assertFalse(Path(arg).is_absolute())
                        self.assertNotIn(" ", arg)
                self.assertEqual(list(out.iterdir()), [out / builder.PLUGIN])
                self.assertEqual((out / builder.PLUGIN).read_bytes(), b"previous")
            finally:
                os.chdir(before)


if __name__ == "__main__":
    unittest.main()
