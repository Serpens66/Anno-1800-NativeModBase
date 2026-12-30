"""Build disposable XML layers from local EnumLab fixtures and verify with Annomod."""
from pathlib import Path
import json
import shutil
import subprocess
from lxml import etree as ET

if not __debug__:
    raise RuntimeError("Run without -O")
LAB = Path(__file__).resolve().parents[1]
OUT = LAB / "out"
from pack_output import destination
PACK = destination(OUT / "RegionalPack14")
DOC = LAB.parents[2] / "SharedMods/Documentation"
cfg = json.loads((DOC / "local.json").read_text(encoding="utf-8-sig"))
exe = (DOC / cfg["tools"]["annomod"]).resolve()
rda = (DOC / cfg["vanillaPath"]).resolve()
asset = Path("data/config/export/main/asset/assets.xml")
high = OUT / "fixed-b2-high"
prefix = "Serp_EnumB2Mod27"
base = [high / (prefix + suffix) for suffix in ("", "Generator", "UI", "Replacements", "Filters", "Sessions")]
dep = OUT / "fixed-live/travel/shared_EventOnGameLoaded"
base.append(dep)

def write(file, text):
    file.parent.mkdir(exist_ok=True, parents=True)
    file.write_text(text.replace("\r\n","\n").rstrip()+"\n", encoding="utf-8", newline="\r\n")

def diff(mod, prior):
    cmd = [exe, "diff", "1800", asset.as_posix(), mod / asset, "--rda", rda, "--mod", mod]
    for m in prior:
        cmd.extend(["--prepatch", m])
    p = subprocess.run(cmd, check=True, capture_output=True)
    status, changed, old = p.stdout.split(b"##annodiff##")
    assert not p.stderr and not any(s in status.lower() for s in (b"warn", b"error", b"no match", b"skipped")), (status[:700],p.stderr[:500])
    print(mod.parent.name, mod.name, "verified diff", flush=True)
    return [ET.fromstring(x, ET.XMLParser(remove_blank_text=True)) for x in (changed, old)]

def layer(name, changes):
    mod = PACK / name / ("Serp_Regional" + name)
    info = {"ModID":mod.name, "Version":"1.0", "Category":{"English":"Test"},
            "ModName":{"English":mod.name},"CreatorName":"Serp",
            "Description":{"English":"Disposable Mod27 fixture only. Do not mix with Mod4."},
            "LoadAfterIds":[prefix, prefix+"UI", prefix+"Costs", prefix+"Found", "shared_EventOnGameLoaded_Serp"],
            "ModDependencies":[prefix,"shared_EventOnGameLoaded_Serp"],"IncompatibleIds":["Serp_EnumB2Mod4"]}
    write(mod / "modinfo.json", json.dumps(info,indent=2))
    write(mod / asset, "<ModOps>\n" + changes.strip() + "\n</ModOps>")
    return mod

def val(root, guid):
    item, = root.xpath(f"./Asset[Values/Standard/GUID='{guid}']/Values")
    return item

def region():
    ai = layer("Follow", """
  <ModOp Type="merge" GUID="1500009863" Path="/Values/Session">
    <SecondPartiesMaySettleHere>1</SecondPartiesMaySettleHere>
    <SecondPartyForceFollowPlayer>1</SecondPartyForceFollowPlayer>
    <SecondPartyMotivation><TargetPopulation>15000002</TargetPopulation><TargetAmount>300</TargetAmount></SecondPartyMotivation>
  </ModOp>""")
    changed, old = diff(ai, base + [high/(prefix+"Travel")])
    before, after = [val(t,1500009863).find("Session") for t in (old,changed)]
    assert before.findtext("SecondPartiesMaySettleHere") == "0"
    assert after.findtext("SecondPartiesMaySettleHere") == after.findtext("SecondPartyForceFollowPlayer") == "1"
    assert after.findtext("SecondPartyMotivation/TargetAmount") == "300"
    assert after.findtext("SecondPartyMotivation/TargetPopulation") == "15000002"
    assert after.findtext("ShipTransferEnabled") == "0" and after.findtext("Region") == "1500009861"
    pier = layer("Pier", """
  <ModOp Type="add" GUID="101642" Path="/Values/Building">
    <AssociatedRegions>Meta;Moderate;Colony01;Arctic;Mod27</AssociatedRegions>
  </ModOp>
  <ModOp Type="add" GUID="141647" Path="/Values/WorkforceTransferFeature/TransferShipForRegion">
    <Mod27><WorkforceTransferShip>101743</WorkforceTransferShip></Mod27>
  </ModOp>
  <ModOp Type="add" GUID="25000189" Path="/Values/ConstructionCategory/BuildingList">
    <Item><Building>101642</Building></Item>
    <Item><Building>1010266</Building></Item>
  </ModOp>
  <ModOp Type="replace" GUID="101642,1010266" Path="/Values/Cost/Costs">
    <Costs><Item><Ingredient>1010017</Ingredient><Amount>100</Amount></Item></Costs>
  </ModOp>
  <ModOp Type="add" GUID="1500004636" Path="/Values/Trigger/ResetTrigger/Values/Trigger/TriggerActions">
    <Item><TriggerAction><Template>ActionUnlockAsset</Template><Values><Action/><ActionUnlockAsset>
      <UnlockAssets>
        <Item><Asset>101642</Asset></Item><Item><Asset>1010266</Asset></Item>
        <Item><Asset>1010343</Asset></Item><Item><Asset>1010372</Asset></Item>
        <Item><Asset>1010371</Asset></Item><Item><Asset>1000178</Asset></Item>
      </UnlockAssets>
    </ActionUnlockAsset></Values></TriggerAction></Item>
  </ModOp>""")
    for mode in ("Found","Costs"):
        changed, old = diff(pier, base + [high/(prefix+mode)])
        for guid in (101642,1010266):
            row = val(changed,guid)
            assert row.xpath("Cost/Costs/Item/Amount/text()") == ["100"]
            assert "Mod27" in row.findtext("Building/AssociatedRegions").split(";")
        assert val(changed,1010266).xpath("Maintenance/Maintenances/Item[Product='1010052']/Amount/text()")==["5"]
        assert val(changed,101642).findtext("Cost/InfluenceCostType")=="WorkforceTransfer"
        assert val(changed,141647).findtext("WorkforceTransferFeature/TransferShipForRegion/Mod27/WorkforceTransferShip")=="101743"
        buildings=val(changed,25000189).xpath("ConstructionCategory/BuildingList/Item/Building/text()")
        assert buildings.count("101642")==buildings.count("1010266")==1
        actions=val(changed,1500004636).xpath("Trigger/ResetTrigger/Values/Trigger/TriggerActions/Item/TriggerAction/Template/text()")
        assert actions==(["ActionUnlockAsset","ActionDelayedActions"] if mode=="Found" else [])+["ActionUnlockAsset"]

def festival():
    rows = OUT/"fixed-c1-fixture/Serp_EnumC1Rows"
    normal = PACK/"Normal"/rows.name
    shutil.copytree(rows,normal,dirs_exist_ok=True)
    fast = PACK/"Fast"/rows.name
    shutil.copytree(rows,fast,dirs_exist_ok=True)
    write(fast/asset,(rows/asset).read_text().replace("</ModOps>", """  <ModOp Type="merge" GUID="141893" Path="/Values/IncidentFestival/HappinessPool">
    <TickInterval>1000</TickInterval>
  </ModOp>
</ModOps>"""))
    for mod in (normal,fast):
        changed, old = diff(mod,[])
        before, after = [val(t,141893).find("IncidentFestival") for t in (old,changed)]
        assert after.findtext("HappinessPool/DrainDuringFestival")=="200"
        if mod==normal:
            assert ET.tostring(before.find("HappinessPool"))==ET.tostring(after.find("HappinessPool"))
        else:
            assert after.findtext("HappinessPool/TickInterval")=="1000"
        assert after.findtext("FestivalTypes/Mod7/BonusAttractiveness")=="337"
        assert after.findtext("FestivalsPerRegion/Mod4/AllowedFestivals")=="Mod7"
        assert after.findtext("FestivalTypes/Stadium15/Effects/Item/Effect")=="6945"
        assert ET.tostring(before.find("FestivalTypes/Stadium15"))==ET.tostring(after.find("FestivalTypes/Stadium15"))
    quest=OUT/"accept-c1/quest/Serp_EnumC1Quest"
    stadium=PACK/"Stadium"/quest.name
    shutil.copytree(quest,stadium,dirs_exist_ok=True)
    original=(quest/asset).read_text()
    assert original.count("<FestivalType>Mod1</FestivalType>")==1
    write(stadium/asset,original.replace("<FestivalType>Mod1</FestivalType>","<FestivalType>Stadium15</FestivalType>"))
    changed, old=diff(stadium,[normal])
    assert val(changed,1500009891).xpath(".//ActionStartFestival/FestivalType/text()")==["Stadium15"]
    assert val(changed,1500009890).findtext(".//ActionStartQuest/InheritQuestArea")=="1"

def championship():
    # Keep the actual reward thresholds, workforce and goods. No quest or stop command.
    mod = PACK / "World" / "Serp_RegionalWorld"
    info = {"ModID":mod.name, "Version":"1.0", "Category":{"English":"Test"},
            "ModName":{"English":mod.name}, "CreatorName":"Serp",
            "IncompatibleIds":["Serp_EnumC1Rows","Serp_EnumC1Quest","Serp_EnumC1Stop"],
            "Description":{"English":"DLC12 championship timer and Mod7 draw on a separate New World copy."}}
    write(mod / "modinfo.json", json.dumps(info,indent=2))
    rows = ET.parse(str(OUT/"fixed-c1-fixture/Serp_EnumC1Rows"/asset))
    row = ET.tostring(rows.find(".//Mod7"),encoding="unicode")
    write(mod / asset, f"""<ModOps>
  <ModOp Type="merge" GUID="6497" Path="/Values/MonumentEvent">
    <PreparationTime>30000</PreparationTime><EventDuration>10000</EventDuration>
  </ModOp>
  <ModOp Type="add" GUID="141893" Path="/Values/IncidentFestival/FestivalTypes">{row}</ModOp>
  <ModOp Type="replace" GUID="141893" Path="/Values/IncidentFestival/FestivalsPerRegion/Colony01/AllowedFestivals">
    <AllowedFestivals>Mod7</AllowedFestivals>
  </ModOp>
</ModOps>""")
    changed, old = diff(mod,[])
    event = val(changed,6497).find("MonumentEvent")
    source = val(old,6497).find("MonumentEvent")
    assert event.xpath("RewardThresholds/Item[Reward='6506']/NeededAttractiveness/text()")==["800"]
    for field, initial, test in (("PreparationTime","2400000","30000"),("EventDuration","600000","10000")):
        assert source.findtext(field)==initial and event.findtext(field)==test
        event.find(field).text=initial
    assert ET.tostring(source)==ET.tostring(event)
    festivals=val(changed,141893).find("IncidentFestival")
    assert festivals.findtext("FestivalsPerRegion/Colony01/AllowedFestivals")=="Mod7"
    assert festivals.findtext("FestivalTypes/Mod7/BonusAttractiveness")=="337"
    assert festivals.findtext("FestivalTypes/Stadium15/Effects/Item/Effect")=="6945"
    assert ET.tostring(festivals.find("FestivalTypes/Stadium15"))==ET.tostring(val(old,141893).find("IncidentFestival/FestivalTypes/Stadium15"))

if __name__=="__main__":
    region()
    festival()
    championship()
    print("Regional fixtures checked")
