"""Build disposable SP quest mods from the local D123, Echo and Region fixtures."""
import json
import re
import shutil
import subprocess
from copy import deepcopy
from pathlib import Path
from lxml import etree as ET

LAB = Path(__file__).resolve().parents[1]
OUT = LAB / "out"
from pack_output import destination
TARGET = destination(OUT / "QuestPack14")
DOC = LAB.parents[2] / "SharedMods/Documentation"
CFG = json.loads((DOC / "local.json").read_text("utf-8-sig"))
ANNO = (DOC / CFG["tools"]["annomod"]).resolve()
RDA = (DOC / CFG["vanillaPath"]).resolve()
XML = Path("data/config/export/main/asset/assets.xml")
BASE = OUT / "D123/third/both/Serp_D123"
SHARED = DOC.parent / "shared_EventOnGameLoaded"
MOD = "Serp_QuestPack14"
IDS = tuple(map(int,Path(__file__).with_name("quest_pack_guids.txt").read_text().split()))
FIRST = IDS[0]
assert len(IDS)==111 and IDS==tuple(range(FIRST,FIRST+111))
EVENTS = ("Start", "Active", "Succeeded", "Aborted", "Failed", "End", "Discarded", "Declined")
if not __debug__:
    raise RuntimeError("Run without -O")


def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(data.rstrip()+"\n", encoding="utf-8", newline="\r\n")


def node(parent, name, value=None, **attrs):
    child = ET.SubElement(parent, name, **attrs)
    if value is not None:
        child.text = str(value)
    return child


def xml(path, tree):
    ET.indent(tree, space="  ")
    put(path, ET.tostring(tree, encoding="unicode"))


def run(*args):
    r = subprocess.run([ANNO, *args], capture_output=True)
    if r.returncode or re.search(rb"warn|error|failed|skipped|no match", r.stderr, re.I):
        raise RuntimeError(r.stderr[:600], r.stdout[:600])
    return r.stdout


def build(n):
    combo = n == 2
    root = TARGET / ("combo" if combo else str(n))
    folder = root / MOD
    info = json.loads((BASE / "modinfo.json").read_text("utf-8-sig"))
    info.update(ModID=MOD,CreatorName="Serp's Mods", ModName={"English": f"Quest Pack 14 ({n})"},
                Description={"English": "Isolated single-player test only"})
    put(folder / "modinfo.json", json.dumps(info, indent=2))
    source = ET.parse(str(BASE / XML), ET.XMLParser(remove_blank_text=True)).getroot()
    patch = ET.Element("ModOps")
    for item in source[:2]:
        assert item.get("GUID") in ("119392", "120244")
        patch.append(deepcopy(item))
    def row(path):
        item, = source.xpath(f"./ModOp[@GUID='151389' and @Path='/Values/{path}']")
        return deepcopy(item)
    scenes = {}
    for item in source:
        if item.get("GUID") in ("2001271", "500060", "500919"):
            op = node(patch, "ModOp", **item.attrib)
            for x in item:
                scenes[x.tag] = node(op, x.tag)
    texts = {lang: ET.Element("ModOps") for lang in ("english", "german")}
    labels = {k: node(t, "ModOp", Type="add", Path="/TextExport/Texts") for k,t in texts.items()}
    manifest = []
    for i in range(1, n+1):
        slot = 111 if combo and i == 2 else i
        guid = FIRST+slot-1
        goal = 100+5*(slot-1)
        tracker = 116 if slot==111 else slot
        book = 115 if slot==111 else slot
        manifest.append(dict(slot=slot, guid=guid, goal=goal, tracker=tracker, book=book))
        key = f"Mod{slot}"
        tokens = node(scenes["QuestMinimaptoken"], key)
        for tag,num in (("QuestObjectives",2001947),("QuestStarters",2001840),("Scanners",2001947)):
            node(tokens,tag,num)
        node(node(scenes["QuestTypes"],key),"Name",guid)
        node(node(scenes["QuestCategoryAssignment"],key),"Category",f"Mod{tracker}")
        heading = node(scenes["QuestCategories"],f"Mod{tracker}")
        node(heading,"Icon",2416)
        node(heading,"CategoryHeadline",guid)
        node(node(scenes["QuestBookCategoryAssignment"],key),"Category",f"Mod{book}")
        node(node(scenes["QuestBookCategories"],f"Mod{book}"),"Text",guid)
        asset = node(node(patch,"ModOp",Type="addNextSibling",GUID="151389"),"Asset")
        node(asset,"Template","TutorialQuest")
        values = node(asset,"Values")
        standard = node(values,"Standard")
        node(standard,"GUID",guid)
        node(standard,"Name",f"Serp_QuestPack14_{slot:03}")
        node(standard,"IconFilename","data/ui/2kimages/main/3dicons/icon_resident.png")
        quest = node(values,"Quest")
        quest.extend(list(row("Quest")))
        quest.find("QuestCategory").text=key
        quest.find("DescriptionText").text=str(guid)
        node(quest,"StoryText",guid)
        node(quest,"MaxSolveCount",1)
        for event in EVENTS:
            tag = "OnQuest"+event
            action = row("Quest/"+tag)[0]
            filename = f"data/scripts/serpquestpack14/q{slot}_{event.lower()}.lua"
            action.find(".//ScriptFileName").text=filename
            quest.append(action)
            put(folder / filename, f'local f=assert(io.open("Serp_QuestPack14.log","a")) assert(f:write("event {slot} {event}\\n")) assert(f:close())')
        # Inherit the empty precondition list and default objective properties
        # of the template. Do not copy the tutorial's original mission gates.
        for tag in ("PreConditionList","Text","Reward","QuestOptional","QuestDynamicPriority"):
            node(values,tag)
        obj = node(node(node(node(values,"Objectives"),"WinConditions"),"Item"),"Objective")
        node(obj,"Template","StatusQuoObjective")
        fields = node(obj,"Values")
        fields.extend(list(row("Objectives/WinConditions/Item/Objective/Values")))
        fields.find("ConditionPlayerCounter/CounterAmount").text=str(goal)
        node(fields,"ConditionQuestStatusQuo")
        node(fields,"ConditionPropsExecutionPlaceSettings")
        for lang,t in labels.items():
            label=node(t,"Text")
            node(label,"GUID",guid)
            word="Research" if lang=="english" else "Forschung"
            node(label,"Text",f"Q{slot:03} {word} {goal}")
    trigger=deepcopy(source[-1])
    assert trigger.get("GUID")=="1500004636"
    path="data/scripts/serpquestpack14/probe.lua"
    trigger.find(".//ScriptFileName").text=path
    patch.append(trigger)
    xml(folder/XML,patch)
    for lang,t in texts.items():
        xml(folder/f"data/config/gui/texts_{lang}.xml",t)
    put(TARGET/f"{root.name}.json",json.dumps(manifest,indent=2))
    lua=Path(__file__).with_name("quest_pack.lua").read_text("utf8")
    put(folder/path,lua.replace("@SLOTS@",",".join(str(x["slot"]) for x in manifest)).replace("@FIRST@",str(FIRST)))
    if combo:
        for src in [OUT/"C23/live/echomod/Serp_C2Echo"]+[
                OUT/"accept-c1/mods"/("Serp_EnumB2"+name) for name in ("Mod4","Generator","UI","Sessions","Filters","Replacements","Costs","Happiness1")]:
            shutil.copytree(src,root/src.name,dirs_exist_ok=True)
        for name,src in (("Travel","fixed-b2-fixture"),("Found","fixed-b2-ui")):
            mod="Serp_EnumB2"+name
            shutil.copytree(OUT/src/mod,TARGET/"optional"/mod,dirs_exist_ok=True)
            if name=="Travel":
                # Echo can resume on the world map. Entering before publication
                # left the game with a blank view. Choose the region manually.
                path=TARGET/"optional"/mod/XML
                tree=ET.parse(str(path)).getroot()
                enter,=tree.xpath(".//Item[TriggerAction/Template='ActionEnterSession']")
                enter.getparent().remove(enter)
                assert tree.findtext(".//ActionLoadSession/LoadSession")=="1500009863"
                xml(path,tree)
    return folder,manifest


def verify(folder, manifest):
    report=json.loads(run("check",folder,"--game","1800","--rda",RDA,"--mods",SHARED,"--nested","none","--no-guidranges","--json"))
    s=report["summary"]
    assert s["checked"]==s["patches"]==3 and not (s["errors"] or s["warnings"] or s["operationalError"]),report
    msg,new,old=run("diff","1800",XML.as_posix(),folder/XML,"--rda",RDA,"--mod",folder,"--prepatch",SHARED).split(b"##annodiff##")
    assert not re.search(b"warn|error|failed|no match|skipped",msg,re.I),msg
    data=ET.fromstring(new)
    entries={int(a.findtext("Values/Standard/GUID")):a for a in data}
    assert len(entries)==len(data)==len(manifest)+6, (len(entries),len(data))
    for item in manifest:
        i,g=item["slot"],item["guid"]
        a=entries[g]
        assert a.findtext("Template")=="TutorialQuest"
        assert a.findtext("Values/Quest/QuestCategory")==f"Mod{i}"
        assert a.findtext("Values/Quest/DescriptionText")==str(g)
        assert a.findtext("Values/Quest/QuestActivation")=="QuestStart"
        condition,=a.findall(".//ConditionPlayerCounter")
        assert condition.findtext("Context")=="119392" and int(condition.findtext("CounterAmount"))==item["goal"]
        for event in EVENTS:
            path=a.findtext(f"Values/Quest/OnQuest{event}//ScriptFileName")
            assert f"event {i} {event}" in (folder/path).read_text()
        assert entries[500060].findtext(f".//QuestCategoryAssignment/Mod{i}/Category")==f"Mod{item['tracker']}"
        assert entries[500919].findtext(f".//QuestBookCategoryAssignment/Mod{i}/Category")==f"Mod{item['book']}"
        assert entries[2001271].findtext(f".//QuestMinimaptoken/Mod{i}/QuestStarters")=="2001840"
    for lang in ("english","german"):
        labels=ET.parse(str(folder/f"data/config/gui/texts_{lang}.xml")).findall(".//ModOp/Text")
        assert len({l.findtext("Text") for l in labels})==len(manifest)
        assert {int(l.findtext("GUID")) for l in labels}=={x["guid"] for x in manifest}
    print(folder.parent.name,"PASS",len(manifest),"quests, tracker, book, tokens, event scripts, DE+EN")



def joint():
    # Replay the exact component patches in a known dependency order. The
    # one-use founding helper carries its own global cost changes.
    import tempfile
    root=TARGET/"combo"
    for helper in ("Travel","Found",None):
        parts=[root/("Serp_EnumB2"+name) for name in
               ("Mod4","Generator","UI","Sessions","Filters","Replacements","Happiness1")]
        if helper!="Found":
            parts.append(root/"Serp_EnumB2Costs")
        parts.extend([root/"Serp_C2Echo",root/MOD])
        if helper:
            parts.append(TARGET/"optional"/("Serp_EnumB2"+helper))
        patch=ET.Element("ModOps")
        for part in parts:
            patch.extend(ET.parse(str(part/XML)).getroot())
        with tempfile.TemporaryDirectory(dir=TARGET) as tmp:
            path=Path(tmp)/XML
            xml(path,patch)
            msg,new,_=run("diff","1800",XML.as_posix(),path,"--rda",RDA,
                          "--mod",tmp,"--prepatch",SHARED).split(b"##annodiff##")
        assert not re.search(b"warn|error|failed|no match|skipped",msg,re.I),msg[:500]
        data=ET.fromstring(new)
        a={int(x.findtext("Values/Standard/GUID")):x for x in data}
        assert len(a)==len(data)
        assert a[501680].find(".//Item[Session='1500009863']") is not None
        assert {x.text for x in a[2001270].findall(".//GUIDGroup/Mod4/AssetGUID")} >= {"1000178","1010343","1010371","1010372"}
        assert a[25000231].findtext(".//Regions/Mod4/ProductFilter")=="500514"
        assert a[25000035].find(".//RegionMenu/Mod4") is not None
        assert a[1500009861].findtext(".//RegionID")=="Mod4" and 1500009863 in a
        assert a[141576].findtext(".//Mod4/FeatureEnabled")=="1"
        assert a[1010517].findtext(".//Costs/Item[Ingredient='1010196']/Amount")=="0"
        assert len(data.findall(".//RandomIsland/IslandRegion[.='Moderate;Mod4']"))>=90
        assert len(a[2002450].findall(".//Descriptions/Mod1/Choices/Item"))==3
        assert len(a[2002450].findall(".//Descriptions/Mod66/Choices/Item"))==2
        for slot in (1,111):
            assert a[FIRST+slot-1].findtext("Values/Quest/QuestCategory")==f"Mod{slot}"
        assert a[500060].findtext(".//QuestCategoryAssignment/Mod111/Category")=="Mod116"
        assert a[500919].findtext(".//QuestBookCategoryAssignment/Mod111/Category")=="Mod115"
        assert a[2001271].findtext(".//QuestMinimaptoken/Mod111/QuestStarters")=="2001840"
        paths=[x.text for x in a[1500004636].findall(".//ScriptFileName")]
        for p in ("data/scripts/serpc2/probe.lua","data/scripts/serpquestpack14/probe.lua"):
            assert paths.count(p)==1,paths
        print("PASS combined",helper,"assets",len(data))

if __name__=="__main__":
    for n in (2,20,50,111):
        verify(*build(n))
    joint()
