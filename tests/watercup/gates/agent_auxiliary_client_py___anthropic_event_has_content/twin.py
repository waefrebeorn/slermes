"""Twin for agent/auxiliary_client.py:_anthropic_event_has_content.

Pure predicate, loaded by SOURCE so no provider client is constructed (the module builds HTTP clients at
import time). _field is exec'd with it because the function is defined in terms of it.
"""
import base64
import json
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "auxiliary_client.py")
WANTED = ("_field", "_anthropic_event_has_content")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"json": json, "os": os, "re": re}
    for name in WANTED:
        m = re.search(r"^def " + name + r"\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
        if m:
            exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_anthropic_event_has_content"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_anthropic_event_has_content")
        if fn is None:
            raise RuntimeError("reference function not found in source")
        ev = json.loads(base64.b64decode(inputs[idx]).decode("utf-8", "replace"))
        return fn(ev)


_t = _Twin()
trace = _t.trace
run = _t.run
