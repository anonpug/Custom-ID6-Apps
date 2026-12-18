"""Compile test-only ARM objects for QEMU. Does not produce deployable files."""
import argparse
from pathlib import Path
import subprocess
from elftools.elf.elffile import ELFFile

HERE = Path(__file__).resolve().parent
NATIVE = HERE.parents[1]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--zig", default="zig")
    cli.add_argument("--include", type=Path, required=True, help="authorized SDP 6.5 usr/include")
    cli.add_argument("--out", type=Path, required=True, help="new isolated object directory")
    args = cli.parse_args()
    inc = args.include.resolve()
    cpp = inc / "c++/4.4.2"
    triplet = cpp / "arm-unknown-nto-qnx6.5.0eabi"
    if not (triplet / "bits/c++config.h").is_file():
        cli.error("Expected QNX ARM GNU 4.4.2 headers")
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    flags = ["-target", "arm-freestanding-eabi", "-mcpu=cortex_a9+strict_align", "-mfloat-abi=softfp",
             "-mfpu=vfpv3-d16", "-mno-unaligned-access", "-fno-short-enums", "-ffreestanding",
             "-nostdinc", "-D__QNX__", "-D__QNXNTO__", "-D__ARM__", "-D__LITTLEENDIAN__",
             "-D_QNX_SOURCE", "-D__ARMEL__=1", "-isystem", inc, "-Isrc", "-Wall", "-Wextra",
             "-Werror", "-UNDEBUG", "-O2", "-fPIC", "-c"]
    cc = [args.zig, "cc", *flags, "-std=c99"]
    cxx = [args.zig, "c++", "-nostdinc++", "-std=gnu++98", "-isystem", cpp, "-isystem", triplet,
           *flags, "-fno-strict-aliasing", "-fno-exceptions", "-Isdk"]

    def compile_one(command, source, name):
        obj = out / (name + ".o")
        subprocess.run([*command, source, "-o", obj], cwd=NATIVE, check=True)
        # Zig 0.13 can emit an unaligned-access tag despite -mno-unaligned-access.
        with obj.open("rb") as stream:
            attrs = ELFFile(stream).get_section_by_name(".ARM.attributes")
            if not attrs or any(a.tag == "TAG_CPU_UNALIGNED_ACCESS" and a.value != 0
                                for section in attrs.iter_subsections()
                                for group in section.iter_subsubsections()
                                for a in group.iter_attributes()):
                raise ValueError(f"Check ARM alignment for {obj.name}")

    for unit in ("gauge_core", "methanol_mix", "methanol_state", "methanol_ui",
                 "collector", "boost_tone", "dash_screen", "memory_buttons", "diag_link"):
        compile_one(cc, f"src/{unit}.c", unit)
    for path in sorted((NATIVE / "src/most").glob("*.c")):
        compile_one(cc, path, path.stem)
    for suite in ("mix", "properties", "state", "advanced"):
        compile_one(cc, f"tests/test_methanol_{suite}.c", "test_methanol_" + suite)
    for unit in ("eabi", "render", "control"):
        compile_one(cc, HERE / (unit + ".c"), "base" if unit == "control" else unit)
    compile_one(cc, HERE / "peer.c", "peer")
    compile_one(cxx, HERE / "native.cpp", "native")
    compile_one(cxx, HERE / "loader.cpp", "probe")
    compile_one([*cxx, "-DME_UPSTREAM_CONTROL"], HERE / "loader.cpp", "reference")
    # Synthetic inputs for descriptor loading only. Surface zero is invalid
    # for deployment. The loader only reads the descriptor and never calls create.
    compile_one([*cxx, '-DME_PARK_CDS_PAYLOAD="host-park"', "-DME_COLLECTOR_PORT=61001",
                 "-DME_SCREEN_CONTROL_PORT=61002", "-DME_SCREEN_STATUS_PORT=61003",
                 "-DME_SCREEN_SURFACE=0"], "src/methanol.cpp", "methanol")


if __name__ == "__main__":
    main()
