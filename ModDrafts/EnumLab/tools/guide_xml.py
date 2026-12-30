"""Apply the actual documented examples to the extracted Anno 1800 data. No installation."""
from pathlib import Path
from copy import deepcopy
from lxml import etree as ET
import hashlib
import json
import re
import subprocess

if not __debug__:
    raise RuntimeError("Run without -O")

lab = Path(__file__).resolve().parents[1]
native = lab.parents[1]
cfg_file = native.parent / "SharedMods/Documentation/local.json"
cfg = json.loads(cfg_file.read_text(encoding="utf-8-sig"))
tool = (cfg_file.parent / cfg["tools"]["annomod"]).resolve()
rda = Path(cfg["vanillaPath"])
from pack_output import destination
output = destination(lab / "out/Guide14")
target = Path("data/config/export/main/asset/assets.xml")
guide = (native / "NativeEnumExtensions/modding.md").read_text(encoding="utf-8-sig")
blocks = re.findall(r"^```xml\n(.*?)\n```$", guide, re.S|re.M)
names = ["family", "equipment", "icons", "exclusive", "radii", "forest",
         "region", "market", "festival", "festival_checks", "battle", "quests",
         "difficulty", "capital", "credits_reference", "stock_popup", "popup", "popup_action"]
assert len(blocks) == len(names), len(blocks)
snippets = dict(zip(names, blocks))
print("Guide SHA256", hashlib.sha256(guide.encode()).hexdigest(), "blocks", len(blocks))


def patch(name, xml):
    root = output / ("Serp_Guide_" + name)
    (root / target).parent.mkdir(exist_ok=True, parents=True)
    metadata = {"Version":"1.0", "ModID":root.name, "Category":{"English":"Test"},
                "ModName":{"English":root.name}, "Description":{"English":"Offline XML verification only"}}
    (root / "modinfo.json").write_text(json.dumps(metadata, indent=2)+"\n", encoding="utf-8", newline="\r\n")
    (root / target).write_text(xml.strip()+"\n", encoding="utf-8", newline="\r\n")
    return root


def apply(root, *pre):
    command = [tool, "diff", "1800", target.as_posix(), root / target, "--rda", rda, "--mod", root]
    for prior in pre:
        command.extend(("--prepatch", prior))
    result = subprocess.run(command, capture_output=True)
    pieces = result.stdout.split(b"##annodiff##")
    messages = pieces[0] + result.stderr
    if result.returncode or len(pieces)!=3 or re.search(rb"warn|error|failed|no match|skipped", messages, re.I):
        raise ValueError(root.name, messages[:900])
    return [ET.fromstring(x) for x in pieces[1:]]

def single(parent, path):
    found = parent.xpath(path)
    assert len(found) == 1, (path, len(found))
    return found[0]


def check_fields(expected, actual):
    # Repeated children are ordered list entries. Never accept a missing or duplicated row.
    assert expected.tag == actual.tag
    if not len(expected):
        assert (expected.text or "").strip() == (actual.text or "").strip(), (expected.tag, expected.text, actual.text)
    else:
        for tag in dict.fromkeys(e.tag for e in expected if isinstance(e.tag, str)):
            req, have = expected.findall(tag), actual.findall(tag)
            assert len(req) == len(have), (actual.tag, tag, len(req), len(have))
            for x, y in zip(req, have):
                check_fields(x, y)


def as_xml(root):
    return ET.tostring(root, encoding="unicode")


def source(name):
    snippet = snippets[name]
    if snippet.startswith("<ModOps>"):
        return ET.fromstring(snippet.encode())
    if snippet.startswith("<ModOp "):
        return ET.fromstring(("<ModOps>"+snippet+"</ModOps>").encode())
    doc = ET.Element("ModOps")
    if name == "region":
        # Reuse the same three lab assets with the guide's fields in their real contexts.
        root = ET.parse(lab/"out/fixed-b2-fixture/Serp_EnumB2Mod4"/target).getroot()
        for fragment in ET.fromstring(("<Parts>"+snippet+"</Parts>").encode()):
            where = single(root, "ModOp/Asset/Values/"+fragment.tag)
            for field in fragment:
                old = single(where, field.tag)
                where.replace(old, deepcopy(field))
        return root
    if name == "festival_checks":
        root = ET.parse(lab/"out/accept-c1/quest/Serp_EnumC1Quest"/target).getroot()
        for fragment, gid in zip(ET.fromstring(("<Parts>"+snippet+"</Parts>").encode()), [1500009891, 1500009893], strict=True):
            asset = single(root, f"ModOp/Asset[Values/Standard/GUID='{gid}']")
            old = single(asset, ".//"+fragment.tag)
            old.getparent().replace(old, deepcopy(fragment))
        return root
    if name in ("stock_popup","popup_action"):
        gid = "151389" if name == "stock_popup" else "151354"
        op = ET.SubElement(doc, "ModOp", Type="merge", GUID=gid, Path="/Values/Quest")
        entry = snippet if name == "popup_action" else "<Item>"+snippet+"</Item>"
        op.append(ET.fromstring(("<OnQuestStart><IsBaseAutoCreateAsset>1</IsBaseAutoCreateAsset>"
                                "<Values><ActionList><Actions>"+entry+"</Actions></ActionList></Values></OnQuestStart>").encode()))
        return doc
    raise AssertionError(name)


def rows(nodes):
    out = {e.findtext("Values/Standard/GUID"):e for e in nodes}
    assert None not in out and len(out)==len(nodes)
    return out


def check_ops(doc, actual):
    seen = set()
    for op in doc.findall("ModOp"):
        kind = op.get("Type")
        if kind == "addNextSibling":
            for asset in op.findall("Asset"):
                guid = asset.findtext("Values/Standard/GUID")
                check_fields(asset.find("Values"),actual[guid].find("Values"))
                seen.add(guid)
            continue
        for guid in op.get("GUID").split(","):
            seen.add(guid)
            element = single(actual[guid], "."+op.get("Path"))
            if kind == "replace":
                check_fields(op[0],element)
            elif kind == "addPrevSibling":
                for i, node in enumerate(op):
                    check_fields(node,element.getparent()[i])
            else:
                assert kind in ("merge","add")
                for tag in dict.fromkeys(x.tag for x in op):
                    required = op.findall(tag)
                    got = element.findall(tag)
                    if tag == "Item":
                        assert len(got)>=len(required)
                        got = got[-len(required):]
                    assert len(got)==len(required), (guid, tag, len(got), len(required))
                    for x, y in zip(required, got):
                        check_fields(x,y)
    return seen


docs = {k:source(k) for k in names if k!="credits_reference"}
mods = {k:patch(k,as_xml(v)) for k,v in docs.items()}
targets = set()
for name, root in docs.items():
    updated, previous = apply(mods[name])
    current, initial = rows(updated), rows(previous)
    seen = check_ops(root, current)
    targets.update(seen)
    assert seen==set(current), (name,seen,set(current))
    if name=="capital":
        ref = ET.fromstring(snippets["credits_reference"].encode())
        for state in [current,initial]:
            check_fields(ref,single(state["2002450"],"./Values/DifficultySettings/Descriptions/StartCredits"))
    print("PASS",name,sorted(seen),flush=True)

# The guide explicitly permits a separate mod for the two child buildings.
children = ET.Element("ModOps")
for op in list(docs["family"])[1:]:
    children.append(op)
docs["children"] = children
mods["parent"] = patch("parent", as_xml(docs["family"]))
mods["children"] = patch("children", as_xml(children))
del mods["family"]
# Force annomod to report prepatched assets. Inspect its BEFORE image, never the renamed copy.
reporter = patch("reporter", '<ModOps><ModOp Type="merge" GUID="'+','.join(sorted(targets))+
                 '" Path="/Values/Standard"><Name>Offline probe</Name></ModOp></ModOps>')
for reverse in (False, True):
    order = list(mods.values())
    if reverse:
        order.reverse()
    _, prior = apply(reporter, *order)
    combined = rows(prior)
    assert set(combined)==targets, (targets-set(combined),set(combined)-targets)
    for doc in docs.values():
        check_ops(doc, combined)
    print("PASS combined", len(mods), "mods", len(combined), "assets, reverse =", reverse, flush=True)

# Negative control. A second writer to the same quest field wins according to patch order.
control = patch("overlap", '<ModOps><ModOp Type="merge" GUID="151354" Path="/Values/Quest">'
                '<QuestCategory>Mod1</QuestCategory></ModOp></ModOps>')
probe = patch("probe", '<ModOps><ModOp Type="merge" GUID="151354" Path="/Values/Standard">'
              '<Name>Offline probe</Name></ModOp></ModOps>')
for order, expected in [([control, mods["quests"]], "Mod111"), ([mods["quests"], control], "Mod1")]:
    _, prior = apply(probe, *order)
    assert single(rows(prior)["151354"], "./Values/Quest/QuestCategory").text == expected
    print("PASS same-field control", expected)
