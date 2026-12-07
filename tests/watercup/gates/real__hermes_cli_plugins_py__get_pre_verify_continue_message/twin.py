"""twin for hermes_cli/plugins.py:get_pre_verify_continue_message."""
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
    PY_FN = "get_pre_verify_continue_message"
    C_FN = "get_pre_verify_continue_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "invoke_hook", None)
        try:
            if saved is not None:
                mod.invoke_hook = lambda name, **kw: list(fx.get("hook_results") or [])
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod.invoke_hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
