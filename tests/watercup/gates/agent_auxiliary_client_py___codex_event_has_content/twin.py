"""Twin for agent/codex_runtime.py:_codex_event_has_content.

Two things must be exec'd, not one: the predicate AND _CODEX_PROGRESS_DELTA_TYPES, the frozenset it
closes over. Extracting only the def leaves that name undefined and every delta frame answers False --
a constant-cup gate that looks like a port defect. The repo path differs from the gate's old metadata:
the function is DEFINED in agent/codex_runtime.py.
"""
import base64
import json
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "codex_runtime.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"json": json, "os": os, "re": re}
    m = re.search(r"^_CODEX_PROGRESS_DELTA_TYPES\s*=\s*frozenset\(.*?\)\s*$", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    for name in ("_event_field", "_codex_event_has_content"):
        m = re.search(r"^def " + name + r"\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
        if m:
            exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/codex_runtime.py"
    PY_FN = "_codex_event_has_content"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_codex_event_has_content")
        if fn is None:
            raise RuntimeError("reference function not found in source")
        return fn(json.loads(base64.b64decode(inputs[idx]).decode("utf-8", "replace")))


_t = _Twin()
trace = _t.trace
run = _t.run
