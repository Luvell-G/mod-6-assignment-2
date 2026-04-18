import csv
from collections import defaultdict

EVENTS_FILE = "events.csv"

def main():
    events = []
    with open(EVENTS_FILE, "r", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            row["time"] = int(row["time"])
            row["pid"] = int(row["pid"])
            row["thread_id"] = int(row["thread_id"])
            events.append(row)

    if not events:
        print("No events found.")
        return

    max_time = max(e["time"] for e in events)

    cpu_lines = defaultdict(lambda: ["." for _ in range(max_time + 1)])
    page_faults = ["." for _ in range(max_time + 1)]
    tlb_hits = ["." for _ in range(max_time + 1)]
    tlb_misses = ["." for _ in range(max_time + 1)]
    ctx_switches = ["." for _ in range(max_time + 1)]
    thread_switches = ["." for _ in range(max_time + 1)]

    for e in events:
        t = e["time"]
        label = f"P{e['pid']}T{e['thread_id']}"

        if e["type"] == "CPU_BURST":
            cpu_lines[label][t] = "#"
        elif e["type"] == "PAGE_FAULT":
            page_faults[t] = "F"
        elif e["type"] == "TLB_HIT":
            tlb_hits[t] = "H"
        elif e["type"] == "TLB_MISS":
            tlb_misses[t] = "M"
        elif e["type"] == "CONTEXT_SWITCH":
            ctx_switches[t] = "C"
        elif e["type"] == "THREAD_SWITCH":
            thread_switches[t] = "T"

    print("=== Python Timeline Graphs ===")
    print("Time : " + "".join(str(i % 10) for i in range(max_time + 1)))

    for label in sorted(cpu_lines.keys()):
        print(f"{label:6}: {''.join(cpu_lines[label])}")

    print("Faults: " + "".join(page_faults))
    print("TLBHit: " + "".join(tlb_hits))
    print("TLBMis: " + "".join(tlb_misses))
    print("CtxSw : " + "".join(ctx_switches))
    print("ThdSw : " + "".join(thread_switches))

    print("\nLegend:")
    print("# = CPU burst")
    print("F = page fault")
    print("H = TLB hit")
    print("M = TLB miss")
    print("C = context switch")
    print("T = thread switch")

if __name__ == "__main__":
    main()