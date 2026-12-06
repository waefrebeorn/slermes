"""Re-bake and re-record the areas whose fixtures the reference moved under us.

The live reference checkout (<quarry>) is not frozen: between sessions it gained
`cache_warm_until` on SessionUsageResult and a `conversation.cards` capability, and the baker rewrote
33 fixtures with the reference's new answers. A fixture is only true if the PORT reproduces it, so
every area whose fixture moved must be re-baked and re-recorded now: green areas stay green, and RED
areas are the actual port work the drift created.
"""
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PY = ros.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv/Scripts/python.exe")

LIST = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, ".testbin", "drift_areas.txt")
areas = [l.strip() for l in open(LIST, encoding="utf-8") if l.strip()]
print(f"{len(areas)} areas from {os.path.basename(LIST)}", flush=True)
green, red, other = [], [], []
for a in areas:
    bake = subprocess.run([PY, "tests/bake_all_oracles.py", "--only", a, "--exact"],
                          cwd=REPO, capture_output=True, text=True)
    baked_ok = "oracle_ok=1" in bake.stdout or f"OK    {a} " in bake.stdout
    rec = subprocess.run([PY, "tests/watercup/record_expected.py", "--only", a, "--exact", "--force"],
                         cwd=REPO, capture_output=True, text=True)
    line = next((l for l in rec.stdout.splitlines() if a in l), "")
    if "RECORDED_RED" in rec.stdout or "MISMATCH" in bake.stdout:
        red.append((a, line.strip()[:160]))
        print(f"RED   {a}: {line.strip()[:150]}", flush=True)
    elif "RECORDED" in rec.stdout:
        green.append(a)
        print(f"green {a}", flush=True)
    else:
        why = (bake.stdout.strip().splitlines() or ["<no output>"])[-1]
        other.append((a, why[:160]))
        print(f"other {a}: {why[:150]}", flush=True)
print(f"\ngreen={len(green)} red={len(red)} other={len(other)}", flush=True)
for a, w in red + other:
    print(f"  {a}: {w}", flush=True)
