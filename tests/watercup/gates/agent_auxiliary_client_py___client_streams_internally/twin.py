"""Twin for agent/auxiliary_client.py:_client_streams_internally.

The reference is isinstance() over three adapter classes. The fixture is a class NAME, so the twin builds a
real instance of that class WITHOUT calling __init__ (object.__new__), which is exactly what isinstance
looks at, and a plain object for every name that is not one of them.
"""
import base64
import os
import sys

from watercup_twin_runtime import TwinBase

QUARRY = os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent")
WANTED = ("CodexAuxiliaryClient", "AnthropicAuxiliaryClient", "BedrockAuxiliaryClient")
_NS = None


def _load():
    if QUARRY not in sys.path:
        sys.path.insert(0, QUARRY)
    from agent import auxiliary_client as m
    return {"m": m, "classes": {n: getattr(m, n, None) for n in WANTED}}


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_client_streams_internally"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        name = base64.b64decode(inputs[idx]).decode("utf-8", "replace").strip()
        cls = _NS["classes"].get(name)
        obj = object.__new__(cls) if cls is not None else object()
        return _NS["m"]._client_streams_internally(obj)


_t = _Twin()
trace = _t.trace
run = _t.run
