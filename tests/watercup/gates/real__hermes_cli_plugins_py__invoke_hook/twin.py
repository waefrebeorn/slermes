"""twin for hermes_cli/plugins.py:invoke_hook."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "invoke_hook"
    C_FN = "invoke_hook"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_dm = getattr(mod, "_delivery_manager", None)
        try:
            if saved_dm is not None:
                mod._delivery_manager = lambda: types.SimpleNamespace(invoke_hook=lambda name, **kw: list(fx.get("results") or []))
            return ",".join(str(x) for x in self._fn(fx.get("hook_name") or "pre_tool_call"))
        finally:
            if saved_dm is not None:
                mod._delivery_manager = saved_dm


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
