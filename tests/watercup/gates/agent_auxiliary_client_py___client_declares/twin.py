"""Twin for agent/auxiliary_client.py:_client_declares.

The reference reads an ATTRIBUTE off an object; a stub object with exactly the declared flags reproduces
that without importing the provider stack. flag "" and an absent flag both answer False on both sides.
"""
import base64
import json
import os
import re

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "auxiliary_client.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {}
    m = re.search(r"^def _client_declares\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Stub:
    def __init__(self, flags):
        for f in flags:
            setattr(self, f, True)


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_client_declares"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_client_declares")
        if fn is None:
            raise RuntimeError("reference _client_declares not found in source")
        spec = json.loads(base64.b64decode(inputs[idx]).decode("utf-8", "replace"))
        obj = _Stub(spec.get("declared") or [])
        return fn(obj, spec.get("flag") or "")


_t = _Twin()
trace = _t.trace
run = _t.run
