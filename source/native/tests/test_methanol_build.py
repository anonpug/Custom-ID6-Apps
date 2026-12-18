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
    def test_linked_checks_each_workers_own_providers(self):
        paths = [Path(name) for name in ("plugin", "collector", "screen")]
        root = Path("private")
        def inspect(path, kind="ET_DYN", soname=None, dependencies=None):
            if dependencies is None:
                return set(), {"read"} if soname == "libc.so.3" else {"cos"}
            dependencies.add("libc.so.3")
            if path != paths[2]:
                dependencies.add("libm.so.2")
            return {"read", "cos"}, set()
        with patch.object(builder, "check_plugin"), patch.object(builder, "inspect", side_effect=inspect):
            with self.assertRaisesRegex(ValueError, "screen: missing direct imports: cos"):
                builder.check_linked(paths, root, root, set())
            with self.assertRaisesRegex(ValueError, "distinct"):
                builder.check_linked([paths[0], paths[1], paths[1]], root, root, set())

    def test_linked_rejects_unreviewed_library_paths(self):
        paths = [Path(name) for name in ("plugin", "collector", "screen")]
        def inspect(path, kind, dependencies):
            dependencies.update({"libc.so.3", "../other.so"})
            return {"read"}, set()
        with patch.object(builder, "check_plugin"), patch.object(builder, "inspect", side_effect=inspect):
            with self.assertRaisesRegex(ValueError, "unexpected direct dependency"):
                builder.check_linked(paths, Path("."), Path("."), set())

    def test_preflight_reports_all_independent_blockers(self):
        with patch.object(builder, "check_inputs", side_effect=ValueError("wrong pair")) as inputs, \
                patch.object(builder, "compiler", return_value=None), \
                patch.object(builder, "target_header", side_effect=ValueError("no review")) as header, \
                patch("builtins.print") as output:
            self.assertFalse(builder.preflight("firmware", Path("frameworks"), Path("runtime")))
            inputs.assert_called_once_with(Path("frameworks"), Path("runtime"), "firmware")
            header.assert_called_once()
            messages = " ".join(str(call.args) for call in output.call_args_list)
            for reason in ("wrong pair", "Missing QNX compiler", "no review", "No vehicle connection"):
                self.assertIn(reason, messages)

    def test_target_header_rejects_review_template(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "candidate.h"
            p.write_bytes((builder.ROOT / "config/MEthanol-target.h.example").read_bytes())
            with patch.dict(os.environ, {"ME_CONFIG_HEADER": str(p)}):
                with self.assertRaisesRegex(ValueError, "unreviewed proposal"):
                    builder.target_header()
            p.write_text("#define ME_SCREEN_SURFACE 1318\n")
            with patch.dict(os.environ, {"ME_CONFIG_HEADER": str(p)}):
                self.assertEqual(builder.target_header(), p)

    def test_compiler_probe_needs_no_vehicle_files(self):
        with self.assertRaisesRegex(ValueError, "Missing QNX compiler"):
            builder.check_compiler(None)
        def compile_probe(args, cwd, check):
            self.assertTrue(check)
            self.assertIn("_NTO_VERSION != 650", (cwd / "probe.c").read_text())
            self.assertIn("__GNUC_PATCHLEVEL__ != 2", (cwd / "probe.cpp").read_text())
        with patch("builtins.print"), patch.object(builder.subprocess, "run", side_effect=compile_probe) as run, \
                patch.object(builder, "inspect") as inspect:
            builder.check_compiler("qcc")
            self.assertEqual([c.args[0][1] for c in run.call_args_list],
                             ["-V4.4.2,gcc_ntoarmv7le", "-V4.4.2,gcc_ntoarmv7le_gpp"])
            self.assertEqual([c.args[1] for c in inspect.call_args_list], ["ET_REL", "ET_EXEC"])
            self.assertFalse(run.call_args.kwargs["cwd"].exists())

    def test_compiler_probe_rejects_wrong_loader(self):
        with patch.object(builder.subprocess, "run"), \
                patch.object(builder, "inspect", side_effect=[None, ValueError("unexpected QNX loader")]):
            with self.assertRaisesRegex(ValueError, "unexpected QNX loader"):
                builder.check_compiler("qcc")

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

    def test_screen_links_memory_button_dependencies(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            for name in builder.FRAMEWORKS:
                (root / name).touch()
            before = Path.cwd()
            try:
                os.chdir(root)
                def compile_unit(command, check):
                    Path(command[command.index("-o") + 1]).touch()
                with patch.object(builder, "ROOT", root), patch.object(builder, "check_plugin"), \
                        patch.object(builder, "inspect"), \
                        patch.object(builder.subprocess, "run", side_effect=compile_unit) as run:
                    builder.build("qcc", root / "config.h", root, root, False, set())
                screen, = [c.args[0] for c in run.call_args_list if "src/dash_screen.c" in c.args[0]]
                for source in ("src/memory_buttons.c", "src/most/dsi_client.c", "src/most/dsi_bind.c"):
                    self.assertEqual(screen.count(source), 1)
            finally:
                os.chdir(before)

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
