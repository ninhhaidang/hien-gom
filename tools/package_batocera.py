"""Build one offline Batocera Ports archive and run the extracted game on both ARM ABIs."""

from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import os
from pathlib import Path
import shutil
import subprocess as sp
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "build/batocera"
TOOLS = ROOT / "tools/batocera"
DIST = ROOT / "dist"
ARCHES = {"arm64": "linux/arm64", "armhf": "linux/arm/v7"}
TTF = "SDL2_ttf-2.20.2"
DIGEST = "9dc71ed93487521b107a2c4a9ca6bf43fb62f6bddd5c26b055e6b91418a22053"


def run(*cmd):
    sp.run(cmd, check=True, cwd=ROOT)


def get_ttf():
    archive = WORK / "ttf.tar.gz"
    if not archive.exists() or sha256(archive.read_bytes()).hexdigest() != DIGEST:
        run(
            "curl",
            "-fsSL",
            "--retry",
            "3",
            f"https://www.libsdl.org/projects/SDL_ttf/release/{TTF}.tar.gz",
            "-o",
            archive,
        )
    if sha256(archive.read_bytes()).hexdigest() != DIGEST:
        raise RuntimeError("Unexpected SDL_ttf archive")
    (WORK / "ttf").mkdir(exist_ok=True)
    run(
        "tar",
        "-xzf",
        archive,
        "-C",
        WORK / "ttf",
        "--strip-components",
        "1",
        *(f"{TTF}/{f}" for f in ("SDL_ttf.c", "SDL_ttf.h", "LICENSE.txt")),
    )


def compile_game(arch):
    out = WORK / arch
    out.mkdir(exist_ok=True)
    tag = f"hien-gom-build:{arch}"
    run("docker", "build", "--platform", ARCHES[arch], "-t", tag, TOOLS)
    run(
        "docker",
        "run",
        "--rm",
        "--network=none",
        "--platform",
        ARCHES[arch],
        "-v",
        f"{ROOT}:/work:ro",
        "-v",
        f"{out}:/out",
        tag,
        "sh",
        "tools/batocera/compile.sh",
        arch,
    )


def stage(root):
    ports = root / "roms/ports"
    data = ports / "hiengom"
    (data / "assets/art").mkdir(parents=True)
    shutil.copy2(TOOLS / "launch.sh", ports / "Hien Gom.sh")
    shutil.copy2(TOOLS / "README.txt", root / "HUONG-DAN.txt")
    for arch in ARCHES:
        shutil.copy2(WORK / arch / "hiengom", data / f"hiengom-{arch}")
    shutil.copytree(WORK / "arm64/licenses", data / "licenses")
    for d in ("audio", "fonts"):
        shutil.copytree(
            ROOT / "assets" / d,
            data / "assets" / d,
            ignore=shutil.ignore_patterns(".DS_Store"),
        )
    shutil.copy2(ROOT / "assets/levels.txt", data / "assets")
    # Preserve the sprites' square cells while avoiding large textures on handheld GPUs.
    for name, width in {
        "ceramics": 360,
        "boxes": 480,
        "washi": 704,
        "veranda": 704,
    }.items():
        file = f"{name}.png"
        run(
            "magick",
            ROOT / "assets/art" / file,
            "-resize",
            f"{width}x",
            "-strip",
            "PNG32:" + str(data / "assets/art" / file),
        )


def test_zip(arch, extracted):
    out = WORK / f"test-{arch}"
    out.mkdir(exist_ok=True)
    log = out / "launch.log"
    log.unlink(missing_ok=True)
    try:
        run(
            "docker",
            "run",
            "--rm",
            "--network=none",
            "--platform",
            ARCHES[arch],
            "-v",
            f"{extracted}:/card space:ro",
            "-v",
            f"{out}:/userdata/saves/hien-gom",
            "-e",
            "SDL_VIDEODRIVER=dummy",
            "-e",
            "SDL_AUDIODRIVER=dummy",
            "-e",
            "HIENGOM_SELFTEST=1",
            f"hien-gom-build:{arch}",
            "/bin/sh",
            "/card space/roms/ports/Hien Gom.sh",
        )
    finally:
        if log.exists():
            print(log.read_text(), flush=True)
    if (
        f"Launching {arch}" not in log.read_text()
        or "all 20 levels" not in log.read_text()
    ):
        raise RuntimeError(f"Launcher failed on {arch}")


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    DIST.mkdir(exist_ok=True)
    get_ttf()
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(compile_game, ARCHES))
    with tempfile.TemporaryDirectory(dir=WORK) as tmp:
        root = Path(tmp) / "stage"
        stage(root)
        archive = Path(tmp) / "HienGom-Batocera-RG35XX-Plus.zip"
        with ZipFile(archive, "w", ZIP_DEFLATED, compresslevel=9) as z:
            for file in sorted(root.rglob("*")):
                if file.is_file():
                    if file.suffix == ".sh" or file.name.startswith("hiengom-"):
                        file.chmod(0o755)
                    z.write(file, file.relative_to(root))
        unpacked = Path(tmp) / "unpacked"
        run("unzip", "-q", archive, "-d", unpacked)
        for arch in ARCHES:
            test_zip(arch, unpacked)
        final = DIST / archive.name
        os.replace(archive, final)
        print(final, sha256(final.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
