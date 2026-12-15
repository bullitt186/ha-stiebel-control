#!/usr/bin/env python3
"""Delta T needs flow and return from one measuring circuit.

calculated.h (deltaTInputs()) pairs WPVORLAUFIST with RUECKLAUFISTTEMP of the *same*
member: the IWS pair (HEIZMODUL) first, the KESSEL pair as fallback. A model that requests
only one of the two, or both from different members, silently never publishes
delta_t_continuous/delta_t_running — the topic keeps whatever retained value the broker
still has, which looks like a working sensor.

KNOWN_GAPS lists models whose flow/return pair is currently split across members. That is
an upstream leftover, not a decision: the model has no working Delta T until its second
register is verified and added. When a model leaves the list, remove it here so the check
does not hide a regression.

Exit code 0 = ok, 1 = problems found.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "esphome" / "ha-stiebel-control"
ROW = re.compile(r'\{\s*"([A-Z0-9_]+)"\s*,\s*FREQ_[A-Z0-9_]+\s*,\s*(cm_[a-z0-9_]+)\s*\}')

# model -> why its pair is still split
KNOWN_GAPS = {
    "wpl9": "flow from KESSEL, return from MANAGER",
    "ttl33": "return from KESSEL, no flow register requested at all",
}


def rows(path: Path) -> list[tuple[str, str]]:
    return ROW.findall(path.read_text(encoding="utf-8"))


def main() -> int:
    problems = []
    for path in sorted(SRC.glob("signal_requests_*.h")):
        model = path.stem.replace("signal_requests_", "")
        if model == "base":
            continue
        requests = rows(path)
        flow = {member for name, member in requests if name == "WPVORLAUFIST"}
        ret = {member for name, member in requests if name == "RUECKLAUFISTTEMP"}
        # deltaTInputs() pairs the IWS member first and falls back to other members;
        # one member with both registers is enough, fallback pairs may stay incomplete.
        complete = flow & ret
        if complete:
            if model in KNOWN_GAPS:
                problems.append(f"{model}: listed in KNOWN_GAPS but its pair is complete — remove the entry")
            continue
        if model in KNOWN_GAPS:
            continue
        problems.append(
            f"{model}: WPVORLAUFIST from {sorted(flow)} but RUECKLAUFISTTEMP only from "
            f"{sorted(ret)} — no member has both, delta_t_continuous/running never publish")

    for line in problems:
        print(line)
    print(f"{len(problems)} problem(s); {len(list(SRC.glob('signal_requests_*.h'))) - 1} model tables checked")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
