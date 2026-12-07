"""twin for tools/process_registry.py:_emit_output."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_emit_output"
    C_FN = "_emit_output"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        calls = []
        obj = object.__new__(cls)
        obj.on_output = lambda session, chunk: calls.append(chunk)
        session = types.SimpleNamespace(sandbox_key="")
        obj._emit_output(session, fx.get("chunk") or "data")
        return "emitted" if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
