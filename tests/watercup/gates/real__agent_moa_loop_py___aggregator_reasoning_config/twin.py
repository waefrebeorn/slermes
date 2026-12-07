"""twin for agent/moa_loop.py:_aggregator_reasoning_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "_aggregator_reasoning_config"
    C_FN = "_aggregator_reasoning_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_slot_reasoning_config", None)
        try:
            if saved is not None:
                mod._slot_reasoning_config = lambda aggregator: {"effort": "high"}
            r = self._fn(fx.get("aggregator") or {})
            return str(r.get("effort")) if isinstance(r, dict) else "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._slot_reasoning_config = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
