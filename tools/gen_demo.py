#!/usr/bin/env python3
"""Builds demo_data.json for the live page by running the compiled solver."""
import json
import pathlib
import subprocess
import sys
from datetime import datetime, timezone

ROOT = pathlib.Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "buckling"


def run(section, d, length, b=None, k=1.0, e=200e9, sy=250e6, fos=2.5):
    cmd = [str(BIN), "--section", section, "--d", repr(d), "--length", repr(length),
           "--K", repr(k), "--E", repr(e), "--sy", repr(sy), "--fos", repr(fos), "--json"]
    if b is not None:
        cmd += ["--b", repr(b)]
    proc = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if not proc.stdout.strip():
        sys.exit("solver gave no output: " + proc.stderr)
    return json.loads(proc.stdout)


def main():
    if not BIN.exists():
        sys.exit("build the solver first: make")

    cases = []

    cases.append({
        "name": "Slender steel bar",
        "arabic": "عمود صلب نحيف",
        "note": "A 50 mm solid steel bar, 2 m long, pinned at both ends. The slenderness "
                "passes the transition, so Euler governs and the bar fails long before yield.",
        "input": {"section": "round", "d": 0.05, "length": 2.0, "K": 1.0,
                  "E": 200e9, "sy": 250e6, "fos": 2.5},
    })

    cases.append({
        "name": "Stocky steel bar",
        "arabic": "عمود صلب قصير",
        "note": "The same bar at 0.4 m. Now the Johnson parabola applies and the critical "
                "stress sits between half the yield stress and yield itself.",
        "input": {"section": "round", "d": 0.05, "length": 0.4, "K": 1.0,
                  "E": 200e9, "sy": 250e6, "fos": 2.5},
    })

    cases.append({
        "name": "Aluminium strut",
        "arabic": "دعامة ألومنيوم",
        "note": "30 mm aluminium bar, 1.5 m, pinned. Lower modulus means a lower transition "
                "slenderness, so aluminium buckles at a shorter length than steel of the same shape.",
        "input": {"section": "round", "d": 0.03, "length": 1.5, "K": 1.0,
                  "E": 69e9, "sy": 55e6, "fos": 2.0},
    })

    cases.append({
        "name": "Timber post",
        "arabic": "عمود خشبي",
        "note": "A 60 x 60 mm post, 3 m tall, fixed at the base and free at the top, so K = 2 "
                "and the effective length is twice the real height.",
        "input": {"section": "rect", "d": 0.06, "b": 0.06, "length": 3.0, "K": 2.0,
                  "E": 10e9, "sy": 30e6, "fos": 3.0},
    })

    cases.append({
        "name": "Steel column, fixed ends",
        "arabic": "عمود صلب مثبت الطرفين",
        "note": "Fixed ends (K = 0.5) more than double the load a pinned column carries, which is "
                "why real columns are braced at the ends.",
        "input": {"section": "round", "d": 0.08, "length": 3.0, "K": 0.5,
                  "E": 200e9, "sy": 250e6, "fos": 2.5},
    })

    for case in cases:
        i = case["input"]
        case["result"] = run(i["section"], i["d"], i["length"], i.get("b"), i["K"], i["E"],
                             i["sy"], i["fos"])

    curve = []
    for step in range(0, 121):
        length = 0.1 + step * 0.05
        r = run("round", 0.05, length)
        curve.append({"length": round(length, 3), "slenderness": round(r["slenderness"], 3),
                      "stress_mpa": round(r["critical_stress"] / 1e6, 4)})

    payload = {
        "project": "Amer Karim Column Buckling",
        "generated_by": "tools/gen_demo.py",
        "generated_at": datetime.now(timezone.utc).replace(microsecond=0).isoformat(),
        "source": "build/buckling (C solver in src/buckling.c)",
        "curve": curve,
        "cases": cases,
    }
    out = ROOT / "demo_data.json"
    out.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {out.name}: {len(cases)} cases, {len(curve)} curve points")


if __name__ == "__main__":
    main()
