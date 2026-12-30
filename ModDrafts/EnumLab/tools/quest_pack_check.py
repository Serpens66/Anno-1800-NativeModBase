"""Read lab copies, never an installation or profile. Run with -B and assertions enabled."""
import argparse
import collections
import json
from pathlib import Path
import sys
IDS = set(map(int, Path(__file__).with_name('quest_pack_guids.txt').read_text().split()))

LAB = Path(__file__).resolve().parents[1] / "out"
PACK = LAB / "QuestPack14"
sys.path.insert(0,str(LAB/"D123/fixtures"))
from tracker import member, records, unwrap, read_record, parse_header

if not __debug__:
    raise RuntimeError("Run without -O")


def inspect(path):
    data=path.read_bytes()
    flags,tracked=parse_header(records(member(data,"header")))
    rows,fields,sessions=[],[],[]
    for key,v in records(member(data,"data")):
        if key==("MetaGameManager","NativeModBase"):
            fields.append(bytes(v))
        if key==("MetaGameManager","GameSessions","tag1","SessionDesc","SessionGUID"):
            sessions.append(int.from_bytes(v,"little"))
        if key[:4]!=("MetaGameManager","QuestManager","RunningQuests","tag1"):
            continue
        if len(key)==4:
            rows.append({})
        elif v is not None and "/".join(key[4:]) in ("questGUID","QuestID","QuestState/id","QuestAssignee/id","StartSessionGUID"):
            rows[-1]["/".join(key[4:])]=int.from_bytes(v,"little")
    assert len(fields)<=1
    minimized,choices,regions=read_record(unwrap(fields[0]) if fields else None)
    return rows,(flags,tracked,minimized,choices,regions),sessions


def verify(rows,state,sessions,manifest,done,combo,fold):
    selected=[r for r in rows if r.get("questGUID") in IDS]
    ids=[r["questGUID"] for r in selected if r.get("QuestState/id")==2]
    expected=[r["guid"] for r in manifest[done:]]
    assert sorted(ids)==expected,("active",sorted(ids),"wanted",expected)
    for r in selected:
        if r.get("QuestState/id")==2:
            assert r.get("StartSessionGUID")==180023 and r.get("QuestAssignee/id")==0,r
    flags,tracked,minimized,choices,regions=state
    if fold is not None:
        assert minimized is not None and minimized[0]==fold,("tracker",minimized)
    if combo:
        assert choices==[(1,2),(66,1)],choices
        assert 1500009863 in sessions,sessions
        assert any(r["peer"]==0 and r["regionID"]==12 and
                   (r["left"] or r["right"] or r["wheel"]) for r in regions),regions
    print("active",len(ids),"tracked",tracked[0],"vanilla",flags[0],"collapsed",minimized and minimized[0],
          "choices",choices,"region rows",len(regions))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("pack",choices=["20","50","111","combo"])
    cli.add_argument("saves",nargs="*")
    cli.add_argument("--done",type=int,default=0)
    cli.add_argument("--fold",help="peer zero, e.g. 1,116 or none")
    cli.add_argument("--log",help="one fresh run until first save or specified completions")
    args=cli.parse_args()
    manifest=json.loads((PACK/(args.pack+".json")).read_text())
    assert len(manifest)==(2 if args.pack=="combo" else int(args.pack))
    assert 0<=args.done<=len(manifest) and (args.log or args.saves)
    def local(name):
        p=(PACK/name).resolve(strict=True)
        assert p.is_relative_to(PACK.resolve())
        return p
    if args.log:
        events=collections.Counter()
        requests=[]
        for line in local(args.log).read_text().splitlines():
            parts=line.split()
            if parts[:1]==["event"]:
                events[int(parts[1]),parts[2]]+=1
            elif parts[2:3]==["request"]:
                requests.append(int(parts[3]))
            assert "error" not in parts,line
        assert requests==[item["slot"] for item in manifest],requests
        for i,item in enumerate(manifest):
            k=item["slot"]
            for event in ("Start","Active","Succeeded","Failed","Aborted","Discarded","Declined"):
                wanted=int(event in ("Start","Active") or (event=="Succeeded" and i<args.done))
                assert events[k,event]==wanted,(k,event,events[k,event],wanted)
        print("requests",len(requests),"confirmed completions",args.done)
    previous=None
    for save in args.saves:
        path=local(save)
        assert path.suffix.lower()==".a7s"
        rows,state,sessions=inspect(path)
        verify(rows,state,sessions,manifest,args.done,args.pack=="combo",
               None if args.fold is None else [] if args.fold=="none" else list(map(int,args.fold.split(","))))
        if previous is not None:
            assert previous==state,"tracker, selection or region changed between saves"
        previous=state


if __name__=="__main__":
    main()
