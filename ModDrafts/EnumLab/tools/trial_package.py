"""Assemble a local single-player trial from tested Release outputs. No installation."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
from zipfile import ZipFile, ZipInfo

LAB = Path(__file__).resolve().parents[1]
MODULE = LAB.parents[1] / "NativeEnumExtensions"
DLL = "NativeModBase/modules/NativeEnumExtensions.dll"
ASI = "scripts/NativeModBase.asi"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def cache(build, key):
    for line in (build / "CMakeCache.txt").read_text("utf8").splitlines():
        if line.startswith(key + ":"):
            return Path(line.split("=", 1)[1]).resolve(strict=True)
    raise ValueError("Missing build setting " + key)


def document(name, included):
    # Keep local anchors usable. Other documents may only exist in the source checkout.
    def rewrite(m):
        label, target = m.groups()
        path = target.split("#")[0]
        if not path or path in included or target.startswith("https://"):
            return m[0]
        return label + " (source file " + target + ")"
    source = (MODULE / name).read_text("utf8")
    return re.sub(r"\[([^\]\n]+)\]\(([^)\n]+)\)", rewrite, source).replace("\n", "\r\n").encode()


def archive(path, files):
    # Stored members and a fixed timestamp make repeated assembly byte-identical.
    with ZipFile(path, "x") as z:
        for name, data in sorted(files.items()):
            info = ZipInfo(name)
            info.create_system = 0
            info.external_attr = 32
            z.writestr(info, data)
    with ZipFile(path) as z:
        require(z.namelist() == sorted(files) and z.testzip() is None, "Invalid archive")
        for name, data in files.items():
            require(z.read(name) == data, name)


def check_export(host, host_build, files):
    # The install receipt lives outside the export. An extra header must not become SDK input.
    receipt = host_build / "install_manifest_NativeMods.txt"
    paths = [Path(p).resolve(strict=True).relative_to(host).as_posix()
             for p in receipt.read_text("utf8").splitlines()]
    require(len(paths) == len(files) and set(paths) == set(files), "Host manifest mismatch")
    sources = cache(host_build, "CMAKE_HOME_DIRECTORY")
    require(sources.name == "NativeModBase", "Expected standalone NativeModBase build")
    for name, data in files.items():
        if name == ASI:
            original = host_build / "Release/NativeModBase.asi"
        elif name.startswith("licenses/"):
            dep = Path(name).stem.upper()
            original = cache(host_build, "FETCHCONTENT_SOURCE_DIR_" + dep) / (
                "LICENSE" if dep == "LIBFFI" else "LICENSE.txt")
        elif name.startswith("sdk/"):
            original = sources / Path(name).name
        else:
            original = sources / ("package-readme.md" if name == "README.md" else name)
        require(original.read_bytes() == data, "Host export changed: " + name)


def assemble(host, host_build, build, output):
    sdk = host / "sdk/NativeModBase"
    require(cache(build, "NATIVE_MOD_BASE_SDK") == sdk, "Build must use this exported SDK")
    require(cache(build, "CMAKE_HOME_DIRECTORY") == MODULE, "Expected standalone module build")
    lib = build / "Release/NativeEnumExtensions.dll"
    exe = build / "Release/EnumDescriptorTest.exe"
    before = lib.read_bytes()
    subprocess.run([exe, lib], check=True)
    require(before == lib.read_bytes(), "Module changed during verification")
    host_files = {ASI: (host / ASI).read_bytes()}
    for name in ("MinHook.txt", "libffi.txt"):
        host_files["licenses/" + name] = (host / "licenses" / name).read_bytes()
    host_files["README.md"] = (host / "README.md").read_bytes()
    # Distribute the complete independent host export, without consumer files.
    for folder, suffix in (("sdk/NativeModBase", ".h"), ("docs", ".md")):
        for item in (host / folder).glob("*" + suffix):
            host_files[item.relative_to(host).as_posix()] = item.read_bytes()
    require("sdk/NativeModBase/fixed_enum_slots.h" in host_files, "SDK incomplete")
    require(set(host_files) == {p.relative_to(host).as_posix() for p in host.rglob("*") if p.is_file()},
            "Unexpected files in the clean host export")
    docs = ("modding.md", "acceptance.md", "live-checks.md", "trial-checks.md", "guide-checks.md")
    files = {DLL: before, "guide/difficulty.lua": (MODULE / "difficulty.lua").read_bytes()}
    for name in docs:
        files["guide/" + name] = document(name, (*docs, "difficulty.lua"))
    check_export(host, host_build, host_files)
    output.mkdir()
    base = output / "NativeModBase.zip"
    archive(base, host_files)
    readme = (LAB / "trial-readme.md").read_bytes()
    files["README.md"] = readme + ("\r\n## Matching files (SHA-256)\r\n\r\n" +
        "".join(f"- {digest(data)}  {name}\r\n" for name, data in (
            (base.name, base.read_bytes()), (ASI, host_files[ASI]), (DLL, before)))).encode()
    trial = output / "NativeEnumExtensions.zip"
    archive(trial, files)
    checks = "".join(f"{digest(p.read_bytes())}  {p.name}\r\n" for p in (base, trial))
    (output / "SHA256SUMS.txt").write_bytes(checks.encode("ascii"))
    print(checks)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", type=Path, help="Clean standalone NativeMods install prefix")
    parser.add_argument("host_build", type=Path, help="Standalone host build with install receipt")
    parser.add_argument("build", type=Path, help="Tested standalone module build directory")
    parser.add_argument("name", help="New folder name under EnumLab/out")
    args = parser.parse_args()
    require(re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_-]{0,60}", args.name), "Use a simple folder name")
    assemble(args.host.resolve(strict=True), args.host_build.resolve(strict=True),
             args.build.resolve(strict=True), LAB / "out" / args.name)
