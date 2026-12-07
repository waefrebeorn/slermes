"""twin for tools/skill_usage.py:_emit_skill_lifecycle."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "_emit_skill_lifecycle"
    C_FN = "_emit_skill_lifecycle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.lifecycle")
        stub.has_hook = lambda name: False
        stub.invoke_hook = lambda *a, **kw: None
        saved_lc = sys.modules.get("hermes_cli.lifecycle")
        try:
            sys.modules["hermes_cli.lifecycle"] = stub
            r = self._fn(fx.get("skill_name") or "s1", fx.get("action") or "used")
            return "returned" if r is None else "value"
        finally:
            if saved_lc is None:
                sys.modules.pop("hermes_cli.lifecycle", None)
            else:
                sys.modules["hermes_cli.lifecycle"] = saved_lc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
