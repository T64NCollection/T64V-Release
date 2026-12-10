#!/usr/bin/env python3
"""Build the T64V v1.1 Vita installer from this source snapshot."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
SUPPORT = ROOT / "build-support"
VENDOR = ROOT / "third_party/libvita2d"
ART = (
    "sce_sys/icon0.png",
    "sce_sys/livearea/contents/bg.png",
    "sce_sys/livearea/contents/startup.png",
    "sce_sys/livearea/contents/template.xml",
)

def tool(name):
    sdk = os.environ.get("VITASDK")
    installed = Path(sdk) / "bin" / name if sdk else None
    if installed and installed.is_file():
        return str(installed.resolve())
    found = shutil.which(name)
    if found is None:
        raise FileNotFoundError(f"{name} is required. Set VITASDK or add its bin directory to PATH.")
    return found

def run(name, *args):
    subprocess.run([tool(name), *args], cwd=ROOT, check=True)

def library(output):
    source = VENDOR / "source"
    objects = []
    # The release fixes a duplicate free in the local libvita2d cleanup.
    patched = output / "vita2d_fixed.c"
    original = (source / "vita2d.c").read_bytes()
    needle = b"\t// clean up display queue\n\tgpu_free(depthBufferUid);\n"
    if original.count(needle) != 1:
        raise ValueError("unexpected libvita2d cleanup source")
    patched.write_bytes(original.replace(needle, b"\t// clean up display queue\n"))
    for stem in ("vita2d", "vita2d_texture", "vita2d_draw", "utils"):
        src = patched if stem == "vita2d" else source / f"{stem}.c"
        obj = output / f"{stem}.o"
        run("arm-vita-eabi-gcc", "-std=gnu11", "-O2", "-Wall", "-Wextra",
            "-Wno-unused-parameter", "-ffunction-sections", "-fdata-sections",
            "-I", VENDOR / "include", "-c", src, "-o", obj)
        objects.append(obj)
    shaders = VENDOR / "shader/compiled"
    for stem in ("clear_v", "clear_f", "color_v", "color_f", "texture_v", "texture_f", "texture_tint_f"):
        obj = shaders / f"{stem}_gxp.o"
        objects.append(obj)
    archive = output / "libvita2d_min.a"
    run("arm-vita-eabi-ar", "rcs", archive, *objects)
    return archive

def build(output):
    output.mkdir(parents=True, exist_ok=False)
    archive = library(output)
    # vita-elf-create uses the input basename in the module metadata.
    elf = output / "t64v-cold-source-dev.elf"
    args = json.loads((SUPPORT / "link-args.json").read_bytes())
    substitutions = {
        "@archive": str(archive),
        "@elf": str(elf),
        "-Wl,-Map,@map": f"-Wl,-Map,{output / 'runtime.map'}",
    }
    run("arm-vita-eabi-gcc", *(substitutions.get(arg, arg) for arg in args))
    velf = output / "t64v-cold-source-dev.velf"
    executable = output / "eboot.bin"
    sfo = output / "param.sfo"
    run("vita-elf-create", "-s", elf, velf)
    run("vita-make-fself", "-s", "-c", velf, executable)
    run("vita-mksfoex", "-s", "APP_VER=01.10", "-s", "TITLE_ID=T64V00009", "T64V", sfo)
    entries = {name: ROOT / name for name in ART}
    entries.update({
        "sce_sys/param.sfo": sfo,
        "eboot.bin": executable,
        "third_party/libvita2d_LICENSE.txt": VENDOR / "LICENSE",
    })
    vpk = output / "T64V_v1.1.vpk"
    with ZipFile(vpk, "w") as package:
        for name, file in sorted(entries.items()):
            info = ZipInfo(name, (2026, 12, 1, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            package.writestr(info, file.read_bytes())
    with ZipFile(vpk) as package:
        if package.testzip() is not None or set(package.namelist()) != set(entries):
            raise ValueError("unexpected VPK entries or CRC")
    print(f"{vpk}  SHA-256 {hashlib.sha256(vpk.read_bytes()).hexdigest()}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/release",
                        help="new directory for the installer and intermediate files")
    build(parser.parse_args().output.resolve())
