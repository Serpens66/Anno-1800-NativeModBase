"""Run one private-image fixture and check the same reader used for diagnostics."""
import subprocess
import sys
import tempfile
from pathlib import Path

from ore_trace import analyze, require

program, image, profile, root = sys.argv[1:]
directory = Path(tempfile.mkdtemp(prefix=f"trace-{profile}-", dir=root))
subprocess.run([program, image, profile, directory], check=True)
trace, = directory.glob("ore-*.csv")
data = trace.read_text(encoding="ascii")
report = analyze(data, True)
require(report["profile"].startswith(profile), "incorrect build")
require([job["result"] for job in report["loads"]] == [0, 1], "worker outcomes")
require([job["result"] for job in report["writers"]] == [0, 1], "writer outcomes")
write, read = report["codecs"]
require(write["writer_candidate"] == report["writers"][1]["seq"], "writer join")
require(read["job"] == report["loads"][1]["seq"], "wrong reader")
initial, restored, repeated = report["drivers"]
require(restored["load_candidate"][2] == read["seq"] and
        initial["manager"] == write["manager"] and restored["manager"] == read["manager"],
        "queue / component join")
require(read["context"] == restored["context"] and restored["context"], "missing context")
require(report["store_order"] != sorted(report["store_order"]), "nesting lost")
changes = report["changes"]
require(changes[0]["origin"] == "first" and changes[1]["store"] is None, "rejection")
require([c["origin"] for c in changes if c["driver"]] == ["first", "existing", "existing"],
        "driver classification")
require(changes[-1]["entry_guid"] == 1900000001 and changes[-1]["requested_guid"] == 1372
        and changes[-1]["driver"] == repeated["seq"] and changes[-1]["store"], "reset missing")


def altered(event, field, value, seq=None):
    lines = data.splitlines()
    for i, line in enumerate(lines):
        parts = line.split(",")
        if parts[3] == event and (seq is None or parts[0] == str(seq)):
            parts[field] = value
            lines[i] = ",".join(parts)
            return "\n".join(lines)+"\n"
    raise AssertionError(event)


for sample, fixture in [(data, False), (data[:-1], True), (data+"#status,1,67,68,1\n", True),
                        (altered("driver", 0, "22"), True), (altered("change", 8, "1"), True),
                        (altered("store", 4, "0"), True), (altered("changed", 9, "0"), True)]:
    try:
        analyze(sample, fixture)
    except ValueError:
        continue
    raise AssertionError("corrupt trace or wrong evidence class accepted")

for event, field in [("start", 10), ("tail", 12), ("codec", 7), ("start", 13)]:
    # The report pads opaque values to 16 digits but the CSV omits leading
    # zeroes. Target the read sequence so the negative case always mutates it.
    sample = altered(event, field, "0", read["seq"] if event == "codec" else None)
    require(not analyze(sample, True)["drivers"][1]["load_candidate"], "false load association")
require(not analyze(altered("worker", 9, "0"), True)["codecs"][0]["writer_candidate"],
        "false save association")
print("Checked", trace.name, "including negative associations")
