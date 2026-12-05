"""Twin for agent/auxiliary_managed_local.py:_is_managed_local_endpoint.

The function asks the supervisor's state file for the managed netloc. That file is environment, so the twin
injects it exactly as the C API takes it as a parameter -- the fixture value IS the state. Everything else
(urlparse().netloc.lower(), the empty/managed guards) is the real reference.
"""
import base64
import json
import os
import re
from typing import Any, Optional
from urllib.parse import urlparse

from watercup_twin_runtime import TwinBase

SRC = os.path.join(os.environ.get("HERMES_PY", r"C:\Users\eman5\hermes-agent"),
                   "agent", "auxiliary_managed_local.py")
_NS = None


def _load():
    text = open(SRC, encoding="utf-8", errors="replace").read()
    ns = {"urlparse": urlparse, "Optional": Optional, "Any": Any}
    m = re.search(r"^def _is_managed_local_endpoint\(.*?(?=^def |^class |\Z)", text, re.S | re.M)
    if m:
        exec(compile(m.group(0), SRC, "exec"), ns)
    return ns


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_managed_local.py"
    PY_FN = "_is_managed_local_endpoint"

    def call(self, inp, inputs, idx=0):
        global _NS
        if _NS is None:
            _NS = _load()
        fn = _NS.get("_is_managed_local_endpoint")
        if fn is None:
            raise RuntimeError("reference function not found in source")
        spec = json.loads(base64.b64decode(inputs[idx]).decode("utf-8", "replace"))
        managed = spec.get("managed")
        # Reproduce the state-file seam: _managed_local_netloc() returns the fixture's value.
        _NS["_managed_local_netloc"] = lambda: managed
        return fn(spec.get("base_url"))


_t = _Twin()
trace = _t.trace
run = _t.run
