"""twin for agent/context_compressor.py:_last_assistant_index."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_last_assistant_index"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._last_index_with_role
        seen = {}
        def _fake(messages, role):
            seen["role"] = role
            return int(fx.get("idx"))
        try:
            mod._last_index_with_role = _fake
            r = self._fn(list(fx.get("messages") or []))
            return str(r)
        finally:
            mod._last_index_with_role = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
