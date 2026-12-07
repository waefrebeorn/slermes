"""twin for hermes_cli/plugins.py:set_thread_tool_whitelist."""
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
    PY_FN = "set_thread_tool_whitelist"
    C_FN = "set_thread_tool_whitelist"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        wl = getattr(mod, "_thread_tool_whitelist")
        saved = (getattr(wl, "allowed", None), getattr(wl, "fmt", None))
        try:
            self._fn(set(fx.get("allowed") or []), fx.get("deny_msg_fmt") or "denied {tool_name}")
            return ",".join(sorted(str(x) for x in (wl.allowed or []))) + "|" + str(wl.fmt)
        finally:
            wl.allowed, wl.fmt = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
