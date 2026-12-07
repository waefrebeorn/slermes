"""twin for agent/agent_runtime_helpers.py:_log_empty_non_final_heal."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_log_empty_non_final_heal"
    C_FN = "_log_empty_non_final_heal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_state = getattr(mod, "_empty_heal_log_state", None)
        snapshot = dict(saved_state) if isinstance(saved_state, dict) else None
        try:
            if isinstance(saved_state, dict):
                saved_state.clear()
            r = self._fn(int(fx.get("healed") or 1))
            return "returned" if r is None else "value"
        finally:
            if isinstance(saved_state, dict) and snapshot is not None:
                saved_state.clear()
                saved_state.update(snapshot)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
