"""Offline C1 evidence. No game process, save write, patch or game code execution."""
from pathlib import Path
import hashlib
import json
import xml.etree.ElementTree as ET

import capstone
import pefile

if not __debug__:
    raise RuntimeError("Run without -O")

lab = Path(__file__).resolve().parents[1]
docs = lab.parents[1] / "Documentation"
cfg = json.loads((docs / "local.json").read_text(encoding="utf-8-sig"))
data = Path(cfg["vanillaPath"]) / "data/config/export/main/asset"
dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
dis.detail = True


def image(path, digest):
    pe = pefile.PE(str(path), fast_load=True)
    assert hashlib.sha256(pe.__data__).hexdigest() == digest
    return pe


def decoded(pe, addr, size):
    code = pe.get_data(addr, size)
    instructions = list(dis.disasm(code, addr))
    assert sum(i.size for i in instructions) == size
    return instructions


def normalized(pe, addr, size):
    # Relocations only. Keep branches within the window and every field offset.
    buf = bytearray(pe.get_data(addr, size))
    for ins in decoded(pe, addr, size):
        if ins.group(capstone.CS_GRP_BRANCH_RELATIVE) and ins.imm_size == 4:
            if not addr <= ins.operands[-1].imm < addr + size:
                start = ins.address - addr + ins.imm_offset
                buf[start:start+4] = bytes(4)
        if "rip" in ins.op_str:
            start = ins.address - addr + ins.disp_offset
            assert ins.disp_size == 4
            buf[start:start+4] = bytes(4)
    return buf


def rip(pe, addr):
    ins, = decoded(pe, addr, 7)
    assert ins.mnemonic == "lea" and "rip" in ins.op_str
    return addr + ins.size + ins.disp


def direct(pe, addr, target, kind="call"):
    ins, = decoded(pe, addr, 5)
    assert ins.mnemonic == kind and ins.operands[0].imm == target


def check_exes():
    u = image(Path(cfg["gamePath"]) / "Bin/Win64/Anno1800.exe",
              "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535")
    s = image(docs / cfg["nativeReferences"]["steamExe"],
              "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7")
    windows = [
        (0x792870, 0x7961e0, 0x2a5), (0x792f60, 0x7968d0, 0xfe),
        (0x792f00, 0x796870, 0x5a), (0x794b80, 0x7984f0, 0x520),
        (0x7950a0, 0x798a10, 0x3f9), (0x1092ef0, 0x1096890, 0x7c9),
        (0x2277350, 0x227ad00, 0xb1), (0x22791c0, 0x227cb70, 0x90),
        (0x22ca8d7, 0x22ce287, 0x13), (0x22cb972, 0x22cf322, 0x16),
    ]
    for a, b, size in windows:
        assert normalized(u, a, size) == normalized(s, b, size), hex(a)
    for steam, pe in enumerate((u, s)):
        tick = steam * 0x3970
        event = steam * 0x39a0
        xml = steam * 0x39b0
        for site, dest in [(0x792a89, 0x792f60), (0x792ad9, 0x794b80),
                           (0x792af0, 0x795740), (0x792afa, 0x7950a0),
                           (0x792f24, 0x795740), (0x792f2e, 0x7950a0),
                           (0x792f4a, 0x794b80)]:
            direct(pe, site + tick, dest + tick)
        direct(pe, 0x1093514 + event, 0x792f00 + tick)
        direct(pe, 0x227924b + xml, 0x2277350 + xml)
        # Identify property 882 independently of the field names.
        getter = 0x202dae0 + xml
        direct(pe, 0x10934b4 + event, getter)
        if steam:
            direct(pe, getter, 0xfb45f30, "jmp")
            assert pe.get_data(0xfb45f46, 5) == bytes.fromhex("b872030000")
        else:
            direct(pe, getter, 0x72ca6e0, "jmp")
            load, = decoded(pe, 0x72ca6f6, 6)
            assert load.mnemonic == "mov" and "rip" in load.op_str
            assert pe.get_data(0x72ca6fc, 5) == bytes.fromhex("3593010000")
            assert int.from_bytes(pe.get_data(0x72ca6fc + load.disp, 4), "little") ^ 0x193 == 882
        switch = 0x1fe8000 + xml + 0x7868 + 4 * 882
        case = int.from_bytes(pe.get_data(switch, 4), "little")
        direct(pe, case + 0x14, 0x22ca440 + xml)
        table = rip(pe, 0x22ca45a + xml)
        assert int.from_bytes(pe.get_data(table + 8, 8), "little") == 0x140000000 + 0x22ca880 + xml
        for site, field in [(0x22ca8db, b"EventDuration"), (0x22cb979, b"CooldownAfterEvent"),
                            (0x22773d8, b"DrainDuringFestival"), (0x22773eb, b"TickInterval")]:
            assert pe.get_data(rip(pe, site + xml), len(field)+1) == field + b"\0"
    print("Both EXE hashes verified.", len(windows), "paired code windows,", sum(i[2] for i in windows), "bytes per profile.")


def content(name, digest):
    raw = (data / name).read_bytes()
    assert hashlib.sha256(raw).hexdigest() == digest
    return raw


def check_xml():
    ds = ET.fromstring(content("datasets.xml", "814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48"))
    names = [e.findtext("Name") for d in ds.iter("DataSet") if d.findtext("Name") == "FestivalType"
             for e in d.findall("Items/Item")]
    assert names[9:] == ["QueenParade"] + ["Stadium" + str(i) for i in range(1, 16)]
    props = ET.fromstring(content("properties-toolone.xml", "bf8b81d19a54ab1e7086bc7d47e0239857335422cec6e299b527ef77d462593b"))
    assert props.findtext(".//IncidentFestival/HappinessPool/TickInterval") == "60000"
    raw = content("assets.xml", "08b6cc7023aa1d834f2e6c2042848a3b3e2f13fcc44735a6248f6b6622d42c6a")

    def get(guid, template):
        pos = raw.index(f"<GUID>{guid}</GUID>".encode())
        node = ET.fromstring(raw[raw.rindex(b"<Asset>", 0, pos):raw.index(b"</Asset>", pos)+8])
        assert node.findtext("Template") == template and node.findtext("Values/Standard/GUID") == str(guid)
        return node.find("Values")

    config = get(141893, "Festival").find("IncidentFestival")
    assert config.find("HappinessPool/TickInterval") is None
    assert config.findtext("HappinessPool/DrainDuringFestival") == "200"
    assert config.findtext("HappinessPool/Min") == "-2500" and config.findtext("HappinessPool/Max") == "6000"
    effects = [[int(x.text) for x in config.findall(f"FestivalTypes/{name}/Effects/Item/Effect")] for name in names]
    regions = config.find("FestivalsPerRegion")
    assert [r.tag for r in regions] == ["Moderate", "Colony01", "Africa"]
    assert all(names.index(f) < 10 for r in regions for f in r.findtext("AllowedFestivals").split(";"))
    for offset in range(3):
        event = get(6495 + offset, "MonumentEvent").find("MonumentEvent")
        duration = int(event.findtext("EventDuration"))
        cooldown = int(event.findtext("CooldownAfterEvent"))
        assert duration == 600000 and cooldown == (2+offset)*600000
        rewards = [int(e.text) for e in event.findall("RewardThresholds/Item/Reward")]
        assert len(rewards) == 5
        for i, reward in enumerate(rewards):
            ordinal = 10 + 5*offset + i
            buff = 6931 + ordinal - 10
            grants = get(reward, "MonumentEventReward").findall("Reward/RewardAssets/Item/Reward")
            assert [int(e.text) for e in grants] == [1010190, buff]
            get(buff, "FestivalBuff")
            assert effects[ordinal] == [buff] and [j for j, row in enumerate(effects) if buff in row] == [ordinal]
        print(6495+offset, "event", duration, "cooldown", cooldown, "rewards", rewards)
    print("15 unique stadium buffs, no stadium in the 3 explicit lottery lists.")


if __name__ == "__main__":
    check_exes()
    check_xml()
