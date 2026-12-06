"""twin for agent/auxiliary_client.py:_fallback_chain_entry."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_fallback_chain_entry"
    C_FN = "*auxc_fallback_chain_entry_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_auxiliary_task_config
        try:
            mod._get_auxiliary_task_config = lambda task, _seen=frozenset(): (fx.get("cfg") or {})
            r = self._fn(fx.get("task"), fx.get("label") or "")
            return "none" if r is None else json.dumps(r)
        finally:
            mod._get_auxiliary_task_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
