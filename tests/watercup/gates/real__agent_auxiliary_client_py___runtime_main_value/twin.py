"""twin for agent/auxiliary_client.py:_runtime_main_value."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_runtime_main_value"
    C_FN = "*auxc_runtime_main_value_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._RUNTIME_MAIN_CONTEXT.get()
        try:
            mod._RUNTIME_MAIN_CONTEXT.set(fx.get("runtime"))
            return json.dumps(self._fn(fx.get("field") or ""))
        finally:
            mod._RUNTIME_MAIN_CONTEXT.set(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
