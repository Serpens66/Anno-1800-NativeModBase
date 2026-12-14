"""Read one complete NativeModBase ore observation. No game or save access."""
import argparse
import csv
import json
from collections import Counter, defaultdict, namedtuple
from pathlib import Path

PROFILES = {
    "ubisoft-34203": "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535",
    "steam-34201": "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7",
}
HEADER = "seq,filetime,tid,event,parent,epoch,caller,context,errors,a,b,c,d,e,f"
Row = namedtuple("Row", HEADER.split(","))
ENDS = dict(zip("setup enqueue execute init start writer producer worker codec driver change".split(),
                "mode tail executed initialized started written enqueued worked serialized allocated changed".split()))


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def analyze(data, fixture=False):
    require(data.endswith("\n"), "partial last record")
    lines = csv.reader(data.splitlines(), strict=True)
    head = next(lines, [])
    require(len(head) == 7 and head[0] == "#NMB_ORE_1" and head[1] in PROFILES
            and PROFILES[head[1]] == head[2], "unknown executable or format")
    require(head[6] == ("fixture" if fixture else "diagnostic"), "incorrect evidence type")
    require(next(lines, []) == HEADER.split(","), "unexpected columns")
    steam = head[1].startswith("steam")
    rows, ends, stores = {}, {}, {}
    stacks = defaultdict(list)
    status = None
    epoch = int(fixture)
    for fields in lines:
        if fields[:1] == ["#status"]:
            require(len(fields) == 5, "bad status")
            _, drained, reserved, dropped = map(int, fields[1:])
            require(drained == len(rows) and drained <= reserved <= 65536 and not dropped,
                    "inconsistent status or dropped events")
            status = drained, reserved
            continue
        require(len(fields) == 15, "bad record length")
        r = Row(*(v if i == 3 else int(v, 16 if i in (6, 7) or i >= 9 else 10)
                  for i, v in enumerate(fields)))
        require(r.seq == len(rows)+1 and r.seq <= 65536 and not r.errors,
                f"gap or unreadable observation at {r.seq}")
        stack = stacks[r.tid]
        require(r.parent == (stack[-1] if stack else 0), f"broken frame at {r.seq}")
        if r.event == "active":
            require(r.seq == 1 and r.a == 12, "wrong hook inventory")
        elif r.event == "setup":
            require(not r.b and not r.epoch, "excluded pending setup")
            epoch = 0
        elif r.event == "mode":
            require(not r.a and not r.c, "excluded or overlapping setup")
            if r.epoch:
                s = rows.get(r.parent)
                allowed = (0x34ff5a, 0x350589) if steam else (0x34cc6a, 0x34d299)
                require(s and s.caller in allowed and s.c == r.b and r.d and r.f
                        and r.epoch == r.e == s.d, "invalid setup observation")
                epoch = r.epoch
        else:
            require(epoch and r.epoch == epoch, f"unqualified or crossing setup at {r.seq}")
        if r.event in ENDS:
            stack.append(r.seq)
        elif r.event == "store":
            require(stack and rows[r.parent].event == "change" and r.parent not in stores
                    and r.caller == (0xc1a58b if steam else 0xc16beb), "orphan or duplicate store")
            stores[r.parent] = r.seq
        elif r.event != "active":
            require(stack and ENDS[rows[r.parent].event] == r.event, f"unexpected {r.event}")
            if r.event == "changed":
                require(r.a == int(r.parent in stores), "inconsistent change outcome")
            ends[stack.pop()] = r
        rows[r.seq] = r
    require(rows and rows[1].event == "active" and not any(stacks.values()), "incomplete frames")
    require(fixture or status == (len(rows), len(rows)), "wait for a drained status after the last row")
    require(fixture or any(r.event == "mode" and r.epoch for r in rows.values()), "no ordinary setup")

    def enclosing(r, kind):
        while r.parent:
            r = rows[r.parent]
            if r.event == kind:
                return r
        return None

    def node(r):
        return r.epoch, r.b, r.c, r.d, r.e

    def opaque(value):
        return f"{value:016x}" if value else None

    def unique(items):
        return items[0] if len(items) == 1 else None

    def summary(r):
        return dict(seq=r.seq, epoch=r.epoch, context=opaque(r.context), caller=hex(r.caller))

    changes, drivers, codecs, writes, loads = [], [], [], [], []
    producers, tails, reads, starts = (defaultdict(list) for _ in range(4))
    origins = dict(zip((0x270775, 0x2709b1, 0x14eec1e, 0x154be79) if steam else
                       (0x26d485, 0x26d6c1, 0x14eb25e, 0x15484b9),
                       ("first", "existing", "research_or_script", "xml_action")))
    for r in rows.values():
        if r.event == "tail":
            q = rows[r.parent]
            if r.a == q.a and r[11:14] == q[11:14] and r.f == q.f+1 and r.b:
                tails[node(r)].append(r)
        elif r.event == "start" and ends[r.seq].d+1 == r.f:
            starts[node(r)].append(r)
        elif r.event == "writer":
            ordinary = r.caller == (0xa8d83b if steam else 0xa89e9b)
            writes.append(dict(**summary(r), request=opaque(r.b), control=opaque(r.c),
                               ordinary=ordinary, result=ends[r.seq].a))
        elif r.event == "producer":
            w = enclosing(r, "writer")
            if w and r.a:
                producers[r.epoch, r.a].append((r, w))
        elif r.event == "execute":
            loads.append(dict(**summary(r), node=opaque(r.b), session=r.c, result=ends[r.seq].b,
                              count=r.f, pair=[opaque(r.d), opaque(r.e)]))

    for r in rows.values():
        if r.event == "codec":
            job = enclosing(r, "execute" if r.d else "worker")
            w = None
            if job and r.c == 11 and not r.d:
                w = unique([writer.seq for producer, writer in producers[r.epoch, job.a]
                            if producer.seq < job.seq and ends[job.seq].seq < ends[writer.seq].seq
                            and (fixture or writer.caller == (0xa8d83b if steam else 0xa89e9b))])
            if job and r.c == 7 and r.d and ends[job.seq].b == 1 and r.a and r.context:
                reads[node(job), r.a, r.context].append((job, r))
            codecs.append(dict(**summary(r), manager=opaque(r.a), mode=r.c, direction=r.d,
                               ledger=[r.e, ends[r.seq].b], processed=[r.f, ends[r.seq].c],
                               job=job.seq if job else None, writer_candidate=w,
                               session=(job.c if r.d else job.b) if job else None))
        elif r.event == "driver":
            init = enclosing(r, "init")
            late = r.caller == (0x9995d5 if steam else 0x995c85)
            candidates = []
            if init and init.c == init.f and init.b and init.d and init.e:
                # Reject reused queue identities. A matching tuple is still only an observation.
                tail = unique(tails[node(init)])
                start = unique(starts[node(init)])
                if tail and start:
                    for job, read in reads[node(init), r.a, r.context]:
                        if (tail.a == job.a == start.a and tail.seq < job.seq
                                and ends[job.seq].seq < init.seq and ends[init.seq].seq < start.seq):
                            candidates.append([tail.seq, job.seq, read.seq, init.seq, start.seq])
            drivers.append(dict(**summary(r), manager=opaque(r.a), session=init.c if init else None,
                                route="late" if late else "init" if init else "other",
                                ledger=[r.b, ends[r.seq].b], processed=[r.c, ends[r.seq].c],
                                load_candidate=unique(candidates)))
        elif r.event == "change":
            driver = enclosing(r, "driver")
            changes.append(dict(**summary(r), object=opaque(r.a), oid=opaque(r.b), entry_guid=r.c,
                                requested_guid=r.d, category=r.f & 65535, store=stores.get(r.seq),
                                driver=driver.seq if driver else None, origin=origins.get(r.caller, "other")))
    return dict(evidence=head[6], profile=head[1], pid=int(head[3]), process_start=int(head[4]),
                counts=Counter(r.event for r in rows.values()), loads=loads, writers=writes,
                codecs=codecs, drivers=drivers, changes=changes,
                store_order=[rows[i].parent for i in sorted(stores.values())],
                limits="Candidate joins only. No disk commit, object lifetime or save-to-load identity.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--fixture", action="store_true", help="accept offline evidence only")
    args = parser.parse_args()
    try:
        result = analyze(args.trace.read_text(encoding="ascii"), args.fixture)
    except (csv.Error, ValueError, OSError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, indent=2))
