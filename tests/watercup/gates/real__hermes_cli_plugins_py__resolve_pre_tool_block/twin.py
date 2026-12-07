"""twin for hermes_cli/plugins.py:resolve_pre_tool_block."""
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
    PY_FN = "resolve_pre_tool_block"
    C_FN = "resolve_pre_tool_block"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_dispatch_pre_tool_call_hooks", None)
        try:
            if saved is not None:
                mod._dispatch_pre_tool_call_hooks = lambda tool_name, args, **kw: (fx.get("block_msg"), None)
            r = self._fn(fx.get("tool_name") or "mytool", {})
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._dispatch_pre_tool_call_hooks = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
