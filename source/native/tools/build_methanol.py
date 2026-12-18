"""Check private ELF inputs or build the MEthanol development binaries with QNX SDP 6.5."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

try:
    from elftools.common.exceptions import ELFError
    from elftools.elf.elffile import ELFFile
except ModuleNotFoundError as exc:
    raise SystemExit("Install pyelftools in the build Python environment") from exc

ROOT = Path(__file__).resolve().parents[1]
FRAMEWORKS = ("libAppFramework.A.so", "libCoreFramework.A.so")
RUNTIME = {"libm.so": "libm.so.2", "libsocket.so": "libsocket.so.3", "libstdc++.so": "libstdc++.so.6"}
PLUGIN = "libMEthanol.so"


def inspect(path, kind="ET_DYN", soname=None, *, dependencies=None):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        flags = elf["e_flags"]
        if (elf.elfclass != 32 or not elf.little_endian or elf["e_machine"] != "EM_ARM"
                or elf["e_type"] != kind or flags >> 24 != 5 or flags & 0x400):
            raise ValueError(f"{path.name}: expected little-endian ARM EABI5 {kind} without hard-float ABI")
        # Some QNX runtime captures retain loadable segments and QNX_info only.
        dyn = next((s for s in elf.iter_segments() if s["p_type"] == "PT_DYNAMIC"), None)
        if soname:
            if not dyn or [t.soname for t in dyn.iter_tags("DT_SONAME")] != [soname]:
                raise ValueError(f"{path.name}: unexpected SONAME, expected {soname}")
            if soname == PLUGIN:
                needed = {t.needed for t in dyn.iter_tags("DT_NEEDED")}
                if not set(FRAMEWORKS).issubset(needed):
                    raise ValueError("Plugin must link against both BMW frameworks")
        if kind == "ET_EXEC":
            loaders = [s.get_interp_name() for s in elf.iter_segments() if s["p_type"] == "PT_INTERP"]
            if loaders != ["/usr/lib/ldqnx.so.2"]:
                raise ValueError(f"{path.name}: unexpected QNX loader")
        if dependencies is not None:
            if not dyn:
                raise ValueError(f"{path.name}: missing dynamic segment")
            dependencies.update(t.needed for t in dyn.iter_tags("DT_NEEDED"))
        table = elf.get_section_by_name(".symtab" if kind == "ET_REL" else ".dynsym")
        if table is None and kind != "ET_REL":
            table = dyn
        if not table:
            raise ValueError(f"{path.name}: missing symbol table")
        imports, exports = set(), set()
        for s in table.iter_symbols():
            if s["st_shndx"] == "SHN_UNDEF":
                if dependencies is not None and s["st_info"]["bind"] == "STB_GLOBAL":
                    imports.add(s.name)
                elif dependencies is None and "bmw" in s.name:
                    imports.add(s.name)
            elif (s["st_info"]["bind"] in ("STB_GLOBAL", "STB_WEAK")
                  and s["st_other"]["visibility"] in ("STV_DEFAULT", "STV_PROTECTED")):
                exports.add(s.name)
        return imports, exports


def check_linked(paths, frameworks, runtime, exports):
    """Check the three binaries against their direct providers without executing them."""
    if len({path.resolve() for path in paths}) != 3:
        raise ValueError("Supply three distinct binaries")
    check_plugin(paths[0], exports)
    providers = {name: frameworks / name for name in FRAMEWORKS}
    providers.update({name: runtime / name for name in (*RUNTIME.values(), "libc.so.3")})
    symbols = {}
    for i, path in enumerate(paths):
        needed = set()
        imports, _ = inspect(path, "ET_EXEC" if i else "ET_DYN", dependencies=needed)
        if not imports or "libc.so.3" not in needed:
            raise ValueError(f"{path.name}: expected dynamic QNX imports")
        for name in sorted(needed):
            if name not in providers:
                raise ValueError(f"{path.name}: unexpected direct dependency {name}")
            if name not in symbols:
                symbols[name] = inspect(providers[name], soname=name)[1]
        missing = imports.difference(*(symbols[name] for name in needed))
        if missing:
            raise ValueError(f"{path.name}: missing direct imports: " + ", ".join(sorted(missing)))
        print(f"{path.name}: {len(imports)} required imports matched by name (static check only)")


def match_profiles(profiles, app, core):
    return sorted(name for name, row in profiles.items() if not row.get("capture_only")
                  and (row["app"], row["core"]) == (app, core))


def check_inputs(frameworks, runtime, firmware):
    pair = [frameworks / name for name in FRAMEWORKS]
    profiles = json.loads((ROOT.parent / "installer-profiles.json").read_text())
    matches = match_profiles(profiles, *(hashlib.sha256(p.read_bytes()).hexdigest() for p in pair))
    if not matches or (firmware and firmware not in matches):
        raise ValueError("Framework pair does not match an eligible installer profile for this firmware")
    exports = set()
    for path in pair:
        exports.update(inspect(path, soname=path.name)[1])
    print("Matching framework profiles:", ", ".join(matches))
    present = [name for name in RUNTIME.values() if (runtime / name).is_file()]
    if present or "NBTEVO_RUNTIME_DIR" in os.environ:
        for name in RUNTIME.values():
            inspect(runtime / name, soname=name)
        print("Runtime ELF headers and SONAMEs checked:", ", ".join(present))
    else:
        print("No runtime overrides, using SDP libraries")
    return exports, bool(present)


def check_plugin(path, exports, *, relocatable=False):
    imports, definitions = inspect(path, "ET_REL" if relocatable else "ET_DYN",
                                   None if relocatable else PLUGIN)
    if "pluginAppInfo" not in definitions or not any("PluginApp" in sym for sym in imports):
        raise ValueError("Missing pluginAppInfo or BMW PluginApp imports")
    missing = imports - exports
    if missing:
        raise ValueError("Unresolved BMW imports: " + ", ".join(sorted(missing)))
    print(f"{path.name}: {len(imports)} BMW symbol names matched (static check only)")


def compiler():
    prefix = "C:/QNX650" if os.name == "nt" else "/opt/qnx650"
    host = os.environ.setdefault("QNX_HOST", prefix + ("/host/win32/x86" if os.name == "nt" else "/host/linux/x86"))
    os.environ.setdefault("QNX_TARGET", prefix + "/target/qnx6")
    os.environ.setdefault("QNX_CONFIGURATION", "C:/Program Files (x86)/QNX Software Systems" if os.name == "nt" else "/etc/qnx")
    os.environ["PATH"] = str(Path(host) / "usr/bin") + os.pathsep + os.environ["PATH"]
    return shutil.which("qcc")


def drivers(qcc):
    common = ["-Wall", "-Wextra", "-Werror", "-Isrc", "-O2"]
    c = [qcc, "-V4.4.2,gcc_ntoarmv7le", "-Wc,-std=c99", *common]
    cpp = [qcc, "-V4.4.2,gcc_ntoarmv7le_gpp", "-lang-c++", "-Wc,-std=gnu++98",
           *common, "-Isdk", "-fno-strict-aliasing", "-fno-exceptions", "-fPIC"]
    return c, cpp


def check_compiler(qcc):
    if not qcc:
        raise ValueError("Missing QNX compiler (qcc). Set QNX_HOST and QNX_TARGET for licensed SDP 6.5")
    guard = """#include <sys/neutrino.h>
#if _NTO_VERSION != 650 || !defined(__QNXNTO__) || !defined(__arm__) || defined(__clang__) || \\
    __GNUC__ != 4 || __GNUC_MINOR__ != 4 || __GNUC_PATCHLEVEL__ != 2
#error Expected QNX SDP 6.5 ARM GCC 4.4.2
#endif
"""
    c, cpp = drivers(qcc)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        (work / "probe.c").write_text(guard + "int me_probe(void) { return 0; }\n", encoding="ascii")
        (work / "probe.cpp").write_text(guard + """#include <string>
extern "C" int me_probe(void);
int main(int argc, char **argv) {
    return argc && !std::string(argv[0]).empty() ? me_probe() : 1;
}
""", encoding="ascii")
        subprocess.run([*c, "-c", "probe.c", "-o", "probe.o"], cwd=work, check=True)
        inspect(work / "probe.o", "ET_REL")
        subprocess.run([*cpp, "probe.cpp", "probe.o", "-lm", "-lsocket", "-o", "probe"],
                       cwd=work, check=True)
        inspect(work / "probe", "ET_EXEC")
    print("QNX SDP 6.5 ARM GCC 4.4.2 C/C++ compile, link and loader checks passed")


def build(qcc, header, frameworks, runtime, use_runtime, exports):
    out = Path("out/methanol-dev")
    out.mkdir(parents=True, exist_ok=True)
    # qcc on Windows cannot reliably link absolute paths containing spaces.
    # Use a fresh relative directory so a later build never reuses stale runtimes.
    with tempfile.TemporaryDirectory(dir=out) as temp:
        work = Path(temp).resolve().relative_to(ROOT)
        for name in FRAMEWORKS:
            shutil.copyfile(frameworks / name, work / name)
        if use_runtime:
            for link, name in RUNTIME.items():
                shutil.copyfile(runtime / name, work / link)
        c, cpp = drivers(qcc)
        link = ["-L" + work.as_posix(), "-lm", "-lsocket"]
        objects = []
        for unit in ("gauge_core", "methanol_mix", "methanol_state", "methanol_ui"):
            obj = (work / (unit + ".o")).as_posix()
            subprocess.run([*c, "-fPIC", "-c", "src/" + unit + ".c", "-o", obj], check=True)
            objects.append(obj)
        plugin = work / PLUGIN
        subprocess.run([*cpp, "-shared", f'-DME_TARGET_CONFIG="{header.as_posix()}"',
                        "src/methanol.cpp", *objects, *((work / name).as_posix() for name in FRAMEWORKS),
                        *link, "-Wl,--allow-shlib-undefined", "-Wl,-soname," + PLUGIN,
                        "-o", plugin.as_posix()], check=True)
        check_plugin(plugin, exports)
        collector, screen = work / "mboost-collector-qnx", work / "dash-screen-qnx"
        subprocess.run([*c, "src/collector.c", "src/boost_tone.c", objects[0], "src/diag_link.c",
                        *sorted(p.as_posix() for p in Path("src/most").glob("*.c")),
                        *link, "-o", collector.as_posix()], check=True)
        subprocess.run([*c, "src/dash_screen.c", "src/memory_buttons.c", "src/most/dsi_client.c",
                        "src/most/dsi_bind.c", link[0], "-lsocket", "-o", screen.as_posix()], check=True)
        for worker in (collector, screen):
            inspect(worker, "ET_EXEC")
        for binary in (plugin, collector, screen):
            binary.replace(out / binary.name)
    print("Development binaries only:", out)


def target_header():
    header = Path(os.environ.get("ME_CONFIG_HEADER", ""))
    if not header.is_absolute() or not header.is_file():
        raise ValueError("ME_CONFIG_HEADER must name an absolute, reviewed target configuration header")
    if header.suffix != ".h":
        raise ValueError("Use a reviewed .h file, not the proposal template")
    # Do not count a copied but deliberately disabled proposal as ready.
    if "#error Review and reserve MEthanol ports and surface" in header.read_text(encoding="utf-8"):
        raise ValueError("Target configuration still contains the unreviewed proposal guard")
    return header


def preflight(firmware, frameworks, runtime):
    """Report every independent build prerequisite; do not stage or install."""
    checks = (
        ("Matching private input pair", lambda: check_inputs(frameworks, runtime, firmware)),
        ("Licensed target compiler probe", lambda: check_compiler(compiler())),
        ("Reviewed config file present (values checked at compile time)", target_header),
    )
    passed = True
    for label, check in checks:
        try:
            check()
        except (OSError, ValueError, ELFError, subprocess.CalledProcessError) as exc:
            print(f"BLOCKED: {label}: {exc}")
            passed = False
        else:
            print(f"PASS: {label}")
    print("Build prerequisites passed." if passed else "Development build is blocked.")
    print("No vehicle connection, installer registration, payload staging or deployment performed. "
          "A passing build preflight is not vehicle approval.")
    return passed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check-inputs", action="store_true")
    mode.add_argument("--preflight", action="store_true", help="Report all build prerequisites for an exact firmware")
    mode.add_argument("--check-compiler", action="store_true", help="Probe SDP without private BMW inputs")
    mode.add_argument("--check-linked", type=Path, nargs=3, metavar=("PLUGIN", "COLLECTOR", "SCREEN"),
                      help="Check direct imports against a full private runtime including libc.so.3")
    mode.add_argument("--check-object", type=Path, help="Check BMW imports of an ARM object without linking")
    parser.add_argument("--firmware", help="Require this exact installer profile")
    args = parser.parse_args()
    if args.check_compiler:
        if args.firmware:
            parser.error("--check-compiler does not validate firmware. Use --check-inputs --firmware instead")
        check_compiler(compiler())
        return
    obj = args.check_object.resolve() if args.check_object else None
    frameworks = Path(os.environ.get("NBTEVO_FRAMEWORKS_DIR", ROOT / "frameworks")).resolve()
    runtime = Path(os.environ.get("NBTEVO_RUNTIME_DIR", ROOT / "runtime")).resolve()
    if args.preflight:
        if not args.firmware:
            parser.error("--preflight requires --firmware")
        if not preflight(args.firmware, frameworks, runtime):
            raise SystemExit(1)
        return
    exports, use_runtime = check_inputs(frameworks, runtime, args.firmware)
    if args.check_linked:
        check_linked(args.check_linked, frameworks, runtime, exports)
    elif obj:
        check_plugin(obj, exports, relocatable=True)
    elif not args.check_inputs:
        qcc = compiler()
        errors = []
        if not qcc:
            errors.append("Missing QNX compiler (qcc)")
        try:
            header = target_header()
        except (OSError, ValueError) as exc:
            errors.append(str(exc))
        if errors:
            raise ValueError("\n".join(errors))
        os.chdir(ROOT)
        check_compiler(qcc)
        build(qcc, header, frameworks, runtime, use_runtime, exports)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, ELFError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error)) from error
