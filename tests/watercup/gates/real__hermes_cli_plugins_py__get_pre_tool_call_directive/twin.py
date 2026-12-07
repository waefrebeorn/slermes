"""twin for hermes_cli/plugins.py:get_pre_tool_call_directive."""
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
    PY_FN = "get_pre_tool_call_directive"
    C_FN = "get_pre_tool_call_directive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_get_pre_tool_call_directive_details", None)
        try:
            if saved is not None:
                mod._get_pre_tool_call_directive_details = lambda tool_name, args, **kw: types.SimpleNamespace(action=fx.get("action"), message=fx.get("message"))
            action, message = self._fn(fx.get("tool_name") or "mytool", {})
            return "%s|%s" % (action, message)
        finally:
            if saved is not None:
                mod._get_pre_tool_call_directive_details = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
