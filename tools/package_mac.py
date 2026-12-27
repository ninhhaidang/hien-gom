"""Create a relocatable, locally signed Apple Silicon demo from a CMake build."""

from pathlib import Path
import os
import tempfile
import plistlib
import shutil
import subprocess as sp

root = Path(__file__).resolve().parents[1]
build = root / "build"
out = root / "dist"
out.mkdir(exist_ok=True)
app = out / "Hiên Gốm.app"
if app.exists():
    shutil.rmtree(app)
shutil.copytree(build / "HienGom.app", app)
contents = app / "Contents"
frameworks = contents / "Frameworks"
frameworks.mkdir(exist_ok=True)
resources = contents / "Resources"
licenses = resources / "Licenses"
licenses.mkdir(exist_ok=True)


def output(*cmd):
    return sp.check_output(cmd, text=True).strip()


def sign(path):
    sp.run(["codesign", "--force", "--sign", "-", path], check=True)


def bundle(source, name=None):
    name = name or source.name
    target = frameworks / name
    if target.exists():
        return
    shutil.copyfile(source, target)
    target.chmod(0o755)
    prefix = source.resolve().parent.parent
    for pattern in (
        "COPYING*",
        "LICENSE*",
        "LGPL*",
        "LICENCE*",
        "COPYRIGHT*",
        "share/licenses/*/*",
    ):
        for item in prefix.glob(pattern):
            if item.is_file():
                shutil.copyfile(item, licenses / (prefix.parent.name + "-" + item.name))
    relocate(target, False, source.parent)


def relocate(binary, main, libdir=None):
    args = [] if main else ["-id", "@loader_path/" + binary.name]
    for entry in output("otool", "-L", binary).splitlines()[1 if main else 2 :]:
        lib = entry.strip().split(" (compatibility")[0]
        if lib.startswith(("/System/", "/usr/lib/")):
            continue
        source = (
            libdir / Path(lib).name
            if lib.startswith(("@rpath/", "@loader_path/"))
            else Path(lib)
        )
        bundle(source)
        replacement = (
            "@executable_path/../Frameworks/" if main else "@loader_path/"
        ) + source.name
        args.extend(["-change", lib, replacement])
    if args:
        sp.run(["install_name_tool", *args, binary], check=True)
    sign(binary)


relocate(contents / "MacOS/HienGom", True)
# SDL2-compat dynamically opens this neighboring library at runtime.
if "libSDL3.dylib" in output("strings", frameworks / "libSDL2-2.0.0.dylib"):
    bundle(Path(output("brew", "--prefix", "sdl3")) / "lib/libSDL3.dylib")

iconset = build / "HienGom.iconset"
iconset.mkdir(exist_ok=True)
for size in (16, 32, 128, 256, 512):
    for scale in (1, 2):
        name = f"icon_{size}x{size}" + ("@2x" if scale == 2 else "") + ".png"
        sp.run(
            [
                "sips",
                "-z",
                str(size * scale),
                str(size * scale),
                build / "icon.png",
                "--out",
                iconset / name,
            ],
            check=True,
            stdout=sp.DEVNULL,
        )
sp.run(
    ["iconutil", "-c", "icns", iconset, "-o", resources / "HienGom.icns"], check=True
)
info = contents / "Info.plist"
plist = plistlib.loads(info.read_bytes())
plist.update(
    CFBundleIconFile="HienGom.icns",
    CFBundleVersion="1",
    NSHighResolutionCapable=True,
    CFBundleDevelopmentRegion="vi",
)
info.write_bytes(plistlib.dumps(plist))
sign(app)
sp.run(["codesign", "--verify", "--strict", "--deep", app], check=True)
# Exercise the exact installed image with no working-directory assets.

with tempfile.TemporaryDirectory() as work:
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    sp.run([contents / "MacOS/HienGom", "--test"], cwd=work, env=env, check=True)
print(app)
