"""twin for agent/auxiliary_client.py:_create_openai_client."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_create_openai_client"
    C_FN = "_create_openai_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_probe = getattr(mod, "_aux_probe_active", None)
        try:
            if saved_probe is not None:
                mod._aux_probe_active = lambda: True
            r = self._fn(api_key=fx.get("api_key") or "k1", base_url=fx.get("base_url") or "https://x.example")
            return "%s|%s" % (type(r).__name__, getattr(r, "api_key", None) or getattr(r, "_api_key", None))
        finally:
            if saved_probe is not None:
                mod._aux_probe_active = saved_probe

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
