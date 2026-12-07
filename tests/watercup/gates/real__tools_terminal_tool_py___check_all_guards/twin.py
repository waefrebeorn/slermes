"""twin for tools/terminal_tool.py:_check_all_guards."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/terminal_tool.py"
    PY_FN = "_check_all_guards"
    C_FN = "_check_all_guards"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_check_all_guards_impl"):
            saved["_check_all_guards_impl"] = getattr(mod, "_check_all_guards_impl")
        try:
            if "_check_all_guards_impl" in saved:
                mod._check_all_guards_impl = lambda command, env_type, approval_callback=None, has_host_access=False: {"ok": True}
            r = self._fn(fx.get("command") or "echo hi", fx.get("env_type") or "local")
            return "ok" if isinstance(r, dict) and r.get("ok") else "other:%s" % type(r).__name__
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
