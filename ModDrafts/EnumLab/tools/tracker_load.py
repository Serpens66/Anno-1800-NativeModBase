"""Build offline scene fixtures. No quest instances or game installation."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile
from lxml import etree as ET

XML = Path("data/config/export/main/asset/assets.xml")
SCENES = (
    (500060, "QuestTrackerScene", "QuestCategoryAssignment", "QuestCategories", "CategoryHeadline"),
    (500919, "QuestBookScene", "QuestBookCategoryAssignment", "QuestBookCategories", "Text"),
)


def fixture(count):
    patch = ET.Element("ModOps")
    for guid, scene, mapping, labels, field in SCENES:
        op = ET.SubElement(patch, "ModOp", Type="merge", GUID=str(guid), Path="/Values/" + scene)
        assignments = ET.SubElement(op, mapping)
        titles = ET.SubElement(op, labels)
        for i in range(count):
            # Sources Mod1..111. Tracker descends from Mod116, book ascends from Mod1.
            target = f"Mod{116-i if guid == 500060 else i+1}"
            ET.SubElement(ET.SubElement(assignments, f"Mod{i+1}"), "Category").text = target
            ET.SubElement(ET.SubElement(titles, target), field).text = "143048" if i % 2 else "410040"
    return patch


def assets(data):
    root = ET.fromstring(data, ET.XMLParser(remove_blank_text=True, remove_comments=True))
    result = {int(row.findtext("Values/Standard/GUID")): row for row in root}
    if root.tag != "Assets" or len(root) != len(result) or set(result) != {500060, 500919}:
        raise ValueError("unexpected changed assets")
    return result


def verify(patch, directory, tool, rda):
    path = directory / XML
    path.parent.mkdir(parents=True)
    path.write_text(ET.tostring(patch, encoding="unicode", pretty_print=True), encoding="utf8", newline="\r\n")
    info = dict(Version="1.0", ModID="Serp_D123", CreatorName="Serp",
                ModName={"English": "Offline scene test"}, Category={"English": "Test"})
    (directory / "modinfo.json").write_text(json.dumps(info), encoding="utf8")
    run = subprocess.run([tool, "diff", "1800", XML.as_posix(), path, "--rda", rda,
                          "--mod", directory], capture_output=True, check=True)
    if re.search(rb"warn|error|failed|no match|skipped", run.stderr, re.I):
        raise ValueError(run.stderr[:500])
    _, new, old = run.stdout.split(b"##annodiff##")
    actual, original = assets(new), assets(old)
    for op in patch:
        guid = int(op.get("GUID"))
        scene = actual[guid].find("." + op.get("Path"))
        before = original[guid].find("." + op.get("Path"))
        for fields in op:
            matched = scene.find(fields.tag)
            for entry in fields:
                row, = matched.findall(entry.tag)
                for leaf in entry:
                    value, = row.findall(leaf.tag)
                    if value.text != leaf.text:
                        raise ValueError((guid, entry.tag, leaf.tag))
            # Compare every original row, including its order and child values.
            names = {entry.tag for entry in fields}
            stock = [ET.tostring(row, method="c14n") for row in matched if row.tag not in names]
            if stock != [ET.tostring(row, method="c14n") for row in before.find(fields.tag)]:
                raise ValueError((guid, fields.tag, "stock changed"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--annomod", required=True, type=Path)
    parser.add_argument("--rda", required=True, type=Path)
    args = parser.parse_args()
    base = Path(__file__).resolve().parents[1] / "out"
    base.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=base) as tmp:
        for count in (20, 50, 99, 100, 111):
            verify(fixture(count), Path(tmp) / str(count), args.annomod, args.rda)
            print(count, "PASS assignments, headings and unchanged stock rows in both scenes")


if __name__ == "__main__":
    main()
