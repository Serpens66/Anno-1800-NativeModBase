"""Run the regular fourteen-category offline checks. See offline-suite.md."""
import argparse
from datetime import datetime, timezone
import hashlib
from itertools import combinations, permutations
from importlib.util import find_spec
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET

TOOLS = Path(__file__).resolve().parent
LAB = TOOLS.parent
OUT = LAB / "out"
NATIVE = LAB.parents[1]
DOC = NATIVE.parent / "SharedMods/Documentation"
PY = [sys.executable, "-B"]
REQUIRED = {"enum_descriptor", "enum_registration", "enum_region_mapping", "enum_saved_directory",
            "enum_active_sources", "both_profile_preflights", "module_loading_and_composition",
            "save_data_codec", "save_data_provider", "native_fixes_sdk_only_module"}
for profile in ("steam", "ubisoft"):
    REQUIRED.update(f"{case}_{profile}" for case in (
        "enum_fixed", "enum_allocation_joint", "enum_bounds", "enum_xml", "battle", "popup",
        "difficulty", "quests", "module_parent_fixed", "collisions"))


# Require the complete order/failure matrix even on the first run in a clean tree.
INTEROP = set()
for profile in ("steam", "ubisoft"):
    for n in range(4):
        for order in permutations("EFL", n):
            cases = ["full"]
            if n == 3:
                cases.extend(("partial", "late", "rollbackE", "rollbackF", "rollbackL"))
            for case in cases:
                INTEROP.add(f"interop_{profile}_{''.join(order) or '-'}_{case}")


# These are consumer expectations, not a second copy of the host's reservation list.
# Check group counts too. A missing capability-only module would still contribute zero places.
MODULES = {
    "E": ("NativeEnumExtensions/Release/NativeEnumExtensions.dll", "serp.nativeenumextensions", 11, 0),
    "F": ("NativeFixes/Release/NativeFixes.dll", "serp.nativefixes", 8, 0),
    "L": ("enum-checks/interop/Release/serp_luaext.dll", "serp.luaext", 29, 36),
    "U": ("NativeUiExtensions/Release/NativeUiExtensions.asi", "serp.nativeuiextensions", 4, 14),
}


def collision_commands(build, image, include_ui):
    modules = "EFLU" if include_ui else "EFL"
    probe = build / "NativeModBase/Release/NmbCollisionTests.exe"
    cases = {}
    for size in range(1, len(modules)+1):
        for subset in combinations(modules, size):
            files = [build / MODULES[m][0] for m in subset]
            places = sum(MODULES[m][3] for m in subset)
            cases["".join(subset)] = [probe, image, *files, "--places", str(places)]
    return cases


def collision_results(log, profile, cases):
    # NmbCollisionTests prints the actual fingerprint-selected profile and one row per owner.
    blocks = log.read_text(encoding="utf-8", errors="replace").splitlines()
    sections = [i for i, line in enumerate(blocks) if line == profile]
    if len(sections) != len(cases):
        raise ValueError(f"{profile} expected {len(cases)} completed plans, got {len(sections)}")
    for case, start, end in zip(cases, sections, sections[1:] + [len(blocks)]):
        output = blocks[start:end]
        rows = [line.split() for line in output if line.startswith("serp.")]
        expected = [f"{owner} {groups} groups, 0 rejected, {places} own places".split()
                    for _, owner, groups, places in (MODULES[m] for m in case)]
        if output[-1] != "ok" or sorted(rows) != sorted(expected):
            raise ValueError(f"{profile} {case} expected {expected}, got {rows}")
    return sorted(cases)


def cache(build):
    values = {}
    for line in (build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith(("#", "//")) or "=" not in line:
            continue
        key, value = line.split("=", 1)
        values[key.split(":")[0]] = value
    return values


def tests(file, required):
    rows = ET.parse(file).findall(".//testcase")
    names = {row.attrib["name"] for row in rows}
    bad = [row.attrib["name"] for row in rows if row.get("status") != "run" or
           any(row.find(tag) is not None for tag in ("error", "failure", "skipped"))]
    if not rows or len(names) != len(rows) or bad or required - names or (required == REQUIRED and len(names) < 111):
        raise ValueError(f"Missing {sorted(required - names)}, unsuccessful {bad}, {len(names)}/{len(rows)} unique")
    return sorted(names)


def signatures():
    files = [NATIVE / "LuaExtension/src/luaext.c", NATIVE / "LuaExtension/lua/serp_luaext.lua", NATIVE / "NativeEnumExtensions/difficulty.lua",
             NATIVE / "NativeEnumExtensions/modding.md", NATIVE / "NativeEnumExtensions/README.md",
             NATIVE / "NativeEnumExtensions/acceptance.md"]
    for root in ("NativeEnumExtensions", "NativeModBase", "NativeFixes", "NativeUiExtensions", "Anno1800Types"):
        folder = NATIVE / root
        files += [p for p in folder.rglob("*") if p.is_file() and p.suffix in
                  (".ini", ".c", ".h", ".cpp", ".hpp", ".inl", ".def", ".asm", ".cmake", ".in") and
                  not any(x.lower() in ("build", "out", ".git") for x in p.relative_to(folder).parts)]
    files += [p for p in TOOLS.rglob("*") if p.suffix in (".py", ".lua", ".cpp", ".txt")]
    files += [NATIVE / p / "CMakeLists.txt" for p in ("", "NativeModBase", "NativeEnumExtensions", "NativeFixes", "NativeUiExtensions")]
    return {p.relative_to(NATIVE).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(set(files)) if p.is_file()}


def changes(old, new):
    return [k for k in sorted(old.keys() | new.keys()) if old.get(k) != new.get(k)]


def report(folder, results, start, end):
    latest = folder.parent / "last-pass.json"
    previous = json.loads(latest.read_text("utf-8")) if latest.is_file() else {}
    before = previous.get("checks", {})
    current = {name: [r["status"], r.get("coverage")] for name, r in results.items()}
    delta = changes(before, current) if previous else []
    drift = changes(start, end)
    lost = {}
    for key, (_, cases) in before.items():
        # Workspace survey totals may legitimately change as local content evolves.
        absent = [] if key == "mod_usage" else sorted(set(cases or []) - set(current.get(key, [None, None])[1] or []))
        if absent or key not in current:
            lost[key] = absent
    ok = bool(results) and not lost and not drift and all(v[0] == "PASS" for v in current.values())
    lines = ["# Offline only", "", "Result " + ("PASS" if ok else "INCOMPLETE"),
             "Compared with " + previous.get("run", "no earlier pass"), ""]
    for name in sorted(set(before) | set(current)):
        if name not in current:
            lines.append(f"- REMOVED {name}")
            continue
        r = results[name]
        note = r.get("detail", "")
        if "coverage" in r:
            note += " (see survey log)" if name == "mod_usage" else f" ({len(r['coverage'])} cases)"
        if name in delta:
            note += " — changed since previous pass"
        lines.append(f"- {r['status']} {name} {r['seconds']:.1f}s {note}")
    for key, cases in lost.items():
        lines.append(f"- Missing from {key} " + (", ".join(cases) if cases else "entire check"))
    if drift:
        lines += ["", "Sources changed during run", *drift]
    diff = changes(previous.get("sources", {}), start) if previous else []
    payload = {"run": folder.name, "checks": current, "sources": start, "changed_inputs": diff,
               "changed_checks": delta, "missing_cases": lost, "drift": drift, "details": results, "pass": ok}
    raw = json.dumps(payload, indent=2, sort_keys=True)
    (folder / "report.json").write_text(raw, "utf-8")
    (folder / "report.md").write_text("\n".join(lines)+"\n", "utf-8")
    if ok:
        tmp = folder / "next.json"
        tmp.write_text(raw, "utf-8")
        tmp.replace(latest)
    return ok


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", required=True, type=Path, help="Dedicated trusted integrated CMake build")
    parser.add_argument("--lua", default="lua53", help="Lua 5.3 executable")
    parser.add_argument("--workspace-mods", action="store_true", help="Also test selected local mods")
    args = parser.parse_args()
    build = args.build.resolve()
    OUT.mkdir(exist_ok=True)
    history = OUT / "OfflineSuite" / ("workspace" if args.workspace_mods else "regular")
    logs = history / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    logs.mkdir(parents=True)
    print(logs, flush=True)
    start = signatures()
    results = {}

    def run(name, commands, *, needs=(), after=(), cwd=NATIVE, modules=(), coverage=None):
        begin = time.monotonic()
        result = results[name] = {"status": "BLOCKED"}
        try:
            missing = [str(p or ("Lua 5.3 " + args.lua if name == "lua53" else "path"))
                       for p in needs if not p or not Path(p).exists()]
            missing += ["Python " + m for m in modules if find_spec(m) is None]
            missing += [k for k in after if results[k]["status"] != "PASS"]
            if missing:
                result["detail"] = "Missing prerequisite " + ", ".join(missing)
                return
            with (logs / (name+".log")).open("wb") as stream:
                for command in commands:
                    subprocess.run(command, cwd=cwd, stdout=stream, stderr=subprocess.STDOUT, check=True)
            if coverage:
                result["coverage"] = coverage()
            result["status"] = "PASS"
        except (OSError, ValueError, KeyError, ET.ParseError, subprocess.CalledProcessError) as error:
            result.update(status="FAIL", detail=str(error))
        finally:
            result["seconds"] = round(time.monotonic()-begin, 3)
            print(name, result["status"], result.get("detail", ""), flush=True)

    def script(name, *args):
        return [*PY, TOOLS / (name+".py"), *args]

    try:
        cfg = cache(build)
        if cfg.get("CMAKE_GENERATOR_PLATFORM") != "x64" or not cfg["CMAKE_GENERATOR"].startswith("Visual Studio"):
            raise ValueError("Expected Visual Studio x64")
        if Path(cfg["CMAKE_HOME_DIRECTORY"]).resolve() != NATIVE or any(
                cfg.get(k) != "ON" for k in ("BUILD_TESTING", "NATIVE_BUILD_ENUM_EXTENSIONS",
                                            "NATIVE_BUILD_FIXES", "NATIVE_BUILD_TYPES", "FETCHCONTENT_FULLY_DISCONNECTED")):
            raise ValueError("Expected this integrated offline checkout with testing enabled")
        cm, ct = cfg["CMAKE_COMMAND"], cfg["CMAKE_CTEST_COMMAND"]
        refs = [cfg["NMB_"+p+"_EXE"] for p in ("UBISOFT", "STEAM")]
        hook = cfg["FETCHCONTENT_SOURCE_DIR_MINHOOK"]
        generator = cfg["CMAKE_GENERATOR"]
    except (OSError, KeyError, TypeError, ValueError) as error:
        results["configuration"] = dict(status="BLOCKED", detail=str(error), seconds=0)
    else:
        def compile_project(path):
            return [cm, "--build", path, "--config", "Release", "--parallel", "3"]

        def ctest(name, path, required, commands, needs):
            xml = logs / (name+".xml")
            cmd = [ct, "--test-dir", path, "-C", "Release", "--output-on-failure",
                   "--no-tests=error", "--output-junit", xml]
            run(name, [*commands, cmd], needs=needs, coverage=lambda: tests(xml, required))

        ctest("native", build, REQUIRED, [compile_project(build)],
              [cm, ct, *refs, hook, cfg.get("FETCHCONTENT_SOURCE_DIR_LIBFFI")])
        for project in ("bench", "interop"):
            src = TOOLS / project
            path = build / "enum-checks" / project
            configure = [cm, "-S", src, "-B", path, "-G", generator, "-A", "x64"]
            if project == "bench":
                run("record", [[*configure, "-DMINHOOK_SOURCE="+hook],
                               [*compile_project(path), "--target", "EnumLabRecord"]], needs=[cm, hook])
            else:
                ctest("interop", path, INTEROP, [configure, compile_project(path)], [cm, ct, src/"CMakeLists.txt"])

        ui_enabled = cfg.get("NATIVE_BUILD_UI_EXTENSIONS") == "ON"
        for profile, image in zip(("ubisoft-34203", "steam-34201"), refs):
            name = "collisions_" + profile
            cases = collision_commands(build, image, ui_enabled)
            inputs = {path for cmd in cases.values() for path in cmd[:-2]}
            run(name, cases.values(), after=["native", "interop"], needs=sorted(inputs, key=str),
                coverage=lambda: collision_results(logs / (name+".log"), profile, cases))

    # A missing native build must not hide independent XML and script failures.
    run("suite_controls", [script("offline_suite_test")])
    run("ranges", [script("check_ranges")], needs=[TOOLS/"check_ranges.py"])
    lua = shutil.which(args.lua)
    run("lua53", [[lua, "-E", "-e", "assert(_VERSION=='Lua 5.3')"]], needs=[lua])
    for name in ("guide_lua", "difficulty_lua"):
        run(name, [[lua, "-E", TOOLS/(name+".lua")]], after=["lua53"],
            needs=[NATIVE/"LuaExtension/lua/serp_luaext.lua"] if name == "difficulty_lua" else [])

    local = DOC / "local.json"
    try:
        config = json.loads(local.read_text("utf-8-sig"))
        tool = (DOC / config["tools"]["annomod"]).resolve()
        rda = (DOC / config["vanillaPath"]).resolve()
    except (OSError, KeyError, TypeError, ValueError) as error:
        results["shared"] = dict(status="BLOCKED", detail=str(error), seconds=0)
    else:
        def xml(name, args, *inputs):
            run(name, [script(name, *args)], needs=[tool, rda, *inputs], modules=["lxml"])

        xml("tracker_load", ["--annomod", tool, "--rda", rda])
        with tempfile.TemporaryDirectory(dir=OUT, prefix="suite-") as tmp:
            args_tmp = ["--scratch", tmp]
            xml("guide_xml", args_tmp, OUT/"fixed-b2-fixture", OUT/"accept-c1/quest")
            xml("regional_pack", args_tmp, OUT/"fixed-b2-high", OUT/"fixed-c1-fixture",
                OUT/"accept-c1/quest", OUT/"fixed-live/travel")
            xml("quest_pack", args_tmp, OUT/"D123/third/both", OUT/"C23/live/echomod",
                OUT/"accept-c1/mods", OUT/"fixed-b2-fixture/Serp_EnumB2Travel",
                OUT/"fixed-b2-ui/Serp_EnumB2Found", DOC.parent/"shared_EventOnGameLoaded")
            run("quest_lua", [[lua, "-E", TOOLS/"quest_pack_test.lua", Path(tmp)/"QuestPack14"]],
                after=["quest_pack", "lua53"], cwd=LAB)
        if args.workspace_mods:
            run("mod_usage", [script("mod_usage", "--diff")], needs=[tool, rda, TOOLS/"mod_usage.py"],
                modules=["lxml"], coverage=lambda: (logs/"mod_usage.log").read_text(
                    encoding="utf-8", errors="replace").splitlines())

    run("festival_check", [script("festival_check")], needs=[NATIVE/"Documentation/local.json"],
        modules=["pefile", "capstone"])
    for name in ("region_forest", "regional_pack_read"):
        run(name, [script(name)], needs=[NATIVE/"Documentation/out/dlc-mine-followup-20261213/inspect_save_slots.py",
                                        OUT/"fixed-live", OUT/"fixed-b2-live", OUT/"accept-c1"])

    def archive(name):
        rows = [json.loads(line)["digest"] for line in (logs/(name+".log")).read_bytes().splitlines()]
        if not rows or len(set(rows)) != len(rows):
            raise ValueError("Expected distinct save hashes")
        return sorted(rows)

    codec = build / "enum-checks/bench/Release/EnumLabRecord.exe"
    for name, options, inputs in (
            ("archives", [], [OUT/p for p in ("fixed-live", "fixed-b2-live", "accept-c1", "C23/live",
                                               "C45/core", "D123/core", "b1-live", "b3-live", "b5-live",
                                               "b6-live", "b7-live")]),
            ("controls", ["--controls"], [NATIVE/"Documentation/out/pirate-bug-followup-20261213",
                                          NATIVE/"ModDrafts/FixLab/out/bug26"])):
        run(name, [script("save_corpus", "--codec", codec, *options)],
            after=["record" if "record" in results else "configuration"],
            needs=[codec, OUT/"D123/fixtures/tracker.py", *inputs], coverage=lambda: archive(name))
    ok = report(logs, results, start, signatures())
    print("PASS" if ok else "INCOMPLETE", logs / "report.md", flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
