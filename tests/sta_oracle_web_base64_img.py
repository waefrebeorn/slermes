#!/usr/bin/env python3
import os
#!/usr/bin/env python3
"""
sta_oracle_web_base64_img.py — oracle for web_convert_base64_images_to_links.
Recomputes tools/web_tools.py:convert_base64_images_to_links on the SAME
inputs the C harness emitted, and exact-compares. When C disagrees, the bug
is in C (fix the C, never the oracle).
"""
import json, subprocess, sys, re
from pathlib import Path

# import the LIVE parent-repo Python module (NOT inside slermes/)
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))
from tools.web_tools import convert_base64_images_to_links as py_fn

# the C harness prints one JSON line per case
_harness_dir = os.environ.get("SLERMES_HARNESS_DIR") or str(
    Path(__file__).resolve().parent / "oracle" / "build")
_harness = next(
    (os.path.join(_harness_dir, c) for c in ("tt_web_base64_img.exe", "tt_web_base64_img")
     if os.path.exists(os.path.join(_harness_dir, c))),
    "/tmp/t_port_web_base64_img",  # externally provided binary
)
proc = subprocess.run(
    [_harness],
    capture_output=True, text=True,
)
if proc.returncode != 0:
    print("HARNESS CRASHED:", proc.stderr); sys.exit(2)

lines = [l for l in proc.stdout.splitlines() if l.strip()]
mism = 0; tot = 0
for ln in lines:
    rec = json.loads(ln)
    tot += 1
    inp = rec["in"]
    c_out = rec["out"]
    py_out = py_fn(inp)
    if c_out != py_out:
        mism += 1
        if mism <= 12:
            print(f"MISMATCH in={inp!r}")
            print(f"  C : {c_out!r}")
            print(f"  PY: {py_out!r}")
print(f"RESULT: {tot - mism}/{tot} match, {mism} mismatch")
sys.exit(1 if mism else 0)
