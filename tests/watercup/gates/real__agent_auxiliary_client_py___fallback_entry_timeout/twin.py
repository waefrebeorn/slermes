"""twin for agent/auxiliary_client.py:_fallback_entry_timeout."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fallback_entry_timeout"
    C_FN = "auxc_fallback_entry_timeout_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._fallback_chain_entry
        try:
            mod._fallback_chain_entry = lambda task, label: fx.get("entry")
            r = self._fn(fx.get("task"), fx.get("label"))
            return "none" if r is None else "%g" % r
        finally:
            mod._fallback_chain_entry = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
