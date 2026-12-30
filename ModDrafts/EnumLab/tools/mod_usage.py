"""Survey local asset XML against the 14 fixed datasets. No installed files or mod code."""
import argparse
from collections import defaultdict
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import subprocess
from tempfile import TemporaryDirectory

from lxml import etree as ET

LAB = Path(__file__).resolve().parents[1]
WORKSPACE = LAB.parents[2]
TARGET = Path("data/config/export/main/asset/assets.xml")
DATASETS = """UniqueType ItemAllocation SocketExclusiveGroup SocketScopeRadiusOverlapCategory
FreeAreaType Region FestivalType GenericPopup DifficultyCategory AttackType AttackableType
QuestCategory QuestTrackerCategory QuestBookCategory""".split()
SLOT = re.compile(r"Mod[0-9]+")
# Limit inspection to the mod collections. Exclude native reference builds and generated lab inputs.
COLLECTIONS = ("Anno-1800-Mods", "SharedMods", "Serp Modpack folder", "BugFixes", "shared-resources",
               "Anno1404SoundsTo1800", "CodeReview")
SAMPLES = {
    "f66a7efaa7786ea701f5be05799d447ca483eedf7189e2e44f9ea16d44f5e5db": "radius",
    "b3c13c282b98050ba53d8f04fad2035e3d134e434f75e59b127b585a52ce2c7f": "filter",
}


def parse(data):
    parser = ET.XMLParser(remove_comments=True, remove_pis=True, resolve_entities=False,
                          load_dtd=False, no_network=True)
    root = ET.fromstring(data, parser)
    if root.getroottree().docinfo.doctype:
        raise ValueError("DTD excluded")
    return root


def inventory(asset):
    props = parse((asset / "properties-toolone.xml").read_bytes())
    sets = parse((asset / "datasets.xml").read_bytes())
    values = {s.findtext("Name"): set(s.xpath("./Items/Item/Name/text()"))
              for s in sets.iter("DataSet") if s.findtext("Name") in DATASETS}
    fields = defaultdict(list)
    for ds in props.iter("DataSet"):
        if ds.text not in values:
            continue
        path = []
        for element in reversed(list(ds.iterancestors())):
            if element.tag in ("Property", "ValueDefinition"):
                path.append(element.findtext("Name"))
                if element.findtext("DataType") == "Array":
                    path.append("*")
                if element.findtext("DataType") == "Vector":
                    path.append("Item")
        key = path[-2] if path[-1] == "*" else path[-1]
        fields[key].append((ds.text, path))
    assert set(values) == {name for rules in fields.values() for name, _ in rules} == set(DATASETS)
    return fields, values


def paths(node):
    # Attribute predicates must not masquerade as payload. Only accept simple path suffixes.
    suffix = []
    for part in (node, *node.iterancestors()):
        if part.tag == "ModOp":
            path = re.sub(r"\[[^\[\]]*\]", "", part.get("Path", ""))
            steps = [step for step in path.split("/") if step]
            if suffix and steps and suffix[0] == steps[-1] and part.get("Type", "").lower() == "replace":
                steps.pop()
            return steps + suffix
        suffix.insert(0, part.tag)
    return suffix


def survey(root, fields, values):
    arrays = {field for field, rules in fields.items() if any(rule[-1] == "*" for _, rule in rules)}
    candidate_parents = arrays | {"ModOp"}
    for node in root.iter("*"):
        parent = node.getparent()
        if (node.tag != "ModOp" and node.tag not in fields and
                (parent is None or parent.tag not in candidate_parents)):
            continue
        path = paths(node)
        if not path:
            continue
        array = len(path) >= 2 and path[-2] in arrays
        key = path[-2] if array else path[-1]
        # ItemConfig/AllocationIcons/Item/Allocation also ends in Item/Allocation.
        # Count each physical node once and skip ambiguous dataset assignments.
        matches = {name for name, rule in fields.get(key, ())
                   if len(path) >= len(rule) and all(a == "*" or a == b for a, b in zip(rule, path[-len(rule):]))}
        if len(matches) != 1:
            continue
        name, = matches
        raw = path[-1] if array else node.text or ""
        for token in map(str.strip, raw.split(";")):
            if token in values[name] or SLOT.fullmatch(token):
                yield name, token, node.sourceline, key


def check_fields(fields, values):
    # Distinguish shared field names, nested array rows, and unrelated text.
    control = parse(b"""<ModOps>
      <ModOp Type="merge" Path="/Values/Building"><ModuleParentType>Mod109</ModuleParentType></ModOp>
      <ModOp Type="replace" Path="/Values/Building/ModuleParentType">
        <ModuleParentType>Mod1</ModuleParentType>
      </ModOp>
      <ModOp Type="merge" Path="/Values/QuestTrackerScene">
        <QuestCategoryAssignment><Mod1><Category>Mod2</Category></Mod1></QuestCategoryAssignment>
      </ModOp>
      <ModOp Type="merge" Path="/Values/QuestBookScene">
        <QuestBookCategoryAssignment><Mod1><Category>Mod3</Category></Mod1></QuestBookCategoryAssignment>
      </ModOp>
      <ModOp Type="add" Path="/Values/ItemConfig/AllocationIcons"><Item><Allocation>Mod1</Allocation></Item></ModOp>
      <!-- <Building><ModuleParentType>Mod7</ModuleParentType></Building> -->
      <ModOp Type="merge" Path="/Values/Other"><ModuleParentType>Mod3</ModuleParentType></ModOp>
    </ModOps>""")
    assert [(n, v) for n, v, *_ in survey(control, fields, values)] == [
        ("UniqueType", "Mod109"), ("UniqueType", "Mod1"),
        ("QuestCategory", "Mod1"), ("QuestTrackerCategory", "Mod2"),
        ("QuestCategory", "Mod1"), ("QuestBookCategory", "Mod3"), ("ItemAllocation", "Mod1")]


def linked(path):
    return path.is_symlink() or bool(getattr(path.lstat(), "st_file_attributes", 0) &
                                    stat.FILE_ATTRIBUTE_REPARSE_POINT)


def sources(base):
    def fail(error):
        raise error
    mods = set()
    for folder, dirs, files in os.walk(base, onerror=fail):
        directory = Path(folder)
        dirs[:] = sorted(d for d in dirs if d not in (".git", "Documentation") and not linked(directory / d))
        if "modinfo.json" in {f.lower() for f in files}:
            mods.add(directory)
        mod = next((p for p in (directory, *directory.parents) if p in mods), None)
        if mod and Path(directory.relative_to(mod).as_posix().lower()).is_relative_to(TARGET.parent):
            for f in sorted(files):
                if f.lower().endswith(".xml") and not f.lower().startswith("texts_") and not linked(directory / f):
                    yield mod, directory / f


def compare(samples, tool, rda, out):
    if set(samples) != set(SAMPLES.values()):
        raise RuntimeError("Missing local sample or changed XML. Verify the source before updating fingerprints.")
    patch = ET.Element("ModOps")
    patch.extend(samples["radius"].findall("./ModOp"))
    patch.extend(samples["filter"].xpath(".//ModOp[@GUID='501516' or @GUID='6000017']"))
    assert len(patch) == 7
    baseline = ET.tostring(patch)
    revised = re.sub(rb"\bMod10\b", b"Mod65529", re.sub(rb"\bMod1\b", b"Mod41", baseline))
    assert revised.count(b"Mod41") == 7 and revised.count(b"Mod65529") == 1

    def diff(xml):
        with TemporaryDirectory(dir=out) as folder:
            root = Path(folder)
            (root / TARGET).parent.mkdir(parents=True)
            (root / TARGET).write_bytes(xml)
            (root / "modinfo.json").write_text(json.dumps({"Version": "1.0", "ModID": "Serp_EnumUsage14",
                "Category": {"English": "Test"}, "ModName": {"English": "Offline usage"},
                "Description": {"English": "Offline test only"}}), encoding="utf-8")
            cmd = [tool, "diff", "1800", TARGET.as_posix(), root / TARGET, "--rda", rda, "--mod", root]
            run = subprocess.run(cmd, capture_output=True, timeout=120)
            pieces = run.stdout.split(b"##annodiff##")
            messages = pieces[0] + run.stderr
            if run.returncode or len(pieces) != 3 or re.search(rb"warn|error|failed|skipped|no match", messages, re.I):
                raise RuntimeError(messages[:1000])
            # annomod emits the modified assets first and the input second.
            return parse(pieces[2]), parse(pieces[1])

    before, original = diff(baseline)
    again, updated = diff(revised)
    for doc in (before, again, original, updated):
        doc[:] = sorted(doc, key=lambda a: a.findtext('Values/Standard/GUID'))
    assert ET.tostring(before) == ET.tostring(again)
    assert len(original) == len(updated) == len(before) > 2
    for doc, radius, allocation in ((original, "Mod10", "Mod1"), (updated, "Mod65529", "Mod41")):
        towers = doc.xpath("./Asset[Template='HarborBuildingAttacker']/Values/ItemContainer")
        assert len(towers) == len(doc) - 2
        for tower in towers:
            assert tower.findtext("SocketScopeRadiusOverlapCategory") == radius
            assert tower.findtext("SocketScopeRadius") == "5"
            tower.find("SocketScopeRadiusOverlapCategory").text = "Mod10"
        config, = doc.xpath("./Asset[Values/Standard/GUID='6000017']/Values/ItemConfig")
        row, = config.findall("AllocationText/" + allocation)
        assert row.findtext("Text") == "1500301991"
        row.tag = "Mod1"
        icon, = config.xpath(f"AllocationIcons/Item[Allocation='{allocation}']/Allocation")
        icon.text = "Mod1"
        for op in patch.xpath("./ModOp[@GUID='501516']"):
            target = "./Asset[Values/Standard/GUID='501516']" + op.get("Path")
            old, = before.xpath(target)
            new, = doc.xpath(target)
            assert new.text == old.text + ";" + allocation
            new.text = old.text + ";Mod1"
    assert ET.tostring(original) == ET.tostring(updated)
    print("Diff passed for 7 operations and", len(original), "assets")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--diff", action="store_true", help="Require the two pinned local mod samples and annomod")
    args = parser.parse_args()
    cfg_file = WORKSPACE / "SharedMods/Documentation/local.json"
    cfg = json.loads(cfg_file.read_text(encoding="utf-8-sig"))
    rda = (cfg_file.parent / cfg["vanillaPath"]).resolve()
    fields, values = inventory(rda / TARGET.parent)
    check_fields(fields, values)
    samples = {}
    mods, files, observations = set(), set(), []
    errors = []
    for collection in COLLECTIONS:
        base = WORKSPACE / collection
        if not base.is_dir() or linked(base):
            print("Unavailable collection:", collection)
            continue
        for mod, file in sources(base):
            data = file.read_bytes()
            try:
                root = parse(data)
            except (ET.XMLSyntaxError, ValueError) as error:
                errors.append([file.relative_to(WORKSPACE).as_posix(), str(error)])
                continue
            mods.add(mod)
            files.add(file)
            sample = SAMPLES.get(hashlib.sha256(data).hexdigest())
            if sample:
                samples[sample] = root
            for name, token, line, field in survey(root, fields, values):
                observations.append((name, token, mod.relative_to(WORKSPACE).as_posix(),
                                     file.relative_to(mod).as_posix(), line, field))
    if not files:
        raise RuntimeError("No readable mod XML in the workspace")
    out = LAB / "out/Usage14"
    out.mkdir(parents=True, exist_ok=True)
    if linked(out) or linked(out.parent):
        raise ValueError("Output directory must be local")
    print("Folders, parsed XML, skipped XML:", len(mods), len(files), len(errors))
    print("Dataset / folders / occurrences / stock ModN slots seen / beyond stock")
    for name in DATASETS:
        seen = [(t, m) for n, t, m, *_ in observations if n == name]
        slots = {t for t, _ in seen if SLOT.fullmatch(t)}
        print(name, len({m for _, m in seen}), len(seen),
              sorted(slots & values[name]), sorted(slots - values[name]))
    if errors:
        raise ValueError(f"{len(errors)} unreadable XML files. First failure: {errors[0]}")
    if args.diff:
        compare(samples, (cfg_file.parent / cfg["tools"]["annomod"]).resolve(), rda, out)
    report = {"diff": args.diff, "folders": len(mods), "files": len(files),
              "columns": ["dataset", "value", "folder", "file", "line", "field"], "rows": observations}
    with TemporaryDirectory(dir=out) as folder:
        receipt = Path(folder) / "survey.json"
        receipt.write_text(json.dumps(report, ensure_ascii=False) + "\n", encoding="utf-8", newline="\r\n")
        receipt.replace(out / receipt.name)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Use Python without -O")
    main()
