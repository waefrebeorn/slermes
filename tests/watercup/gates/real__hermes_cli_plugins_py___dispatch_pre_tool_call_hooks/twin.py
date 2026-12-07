"""twin for hermes_cli/plugins.py:_dispatch_pre_tool_call_hooks."""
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
    PY_FN = "_dispatch_pre_tool_call_hooks"
    C_FN = "_dispatch_pre_tool_call_hooks"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("_get_pre_tool_call_directive_details", "_resolve_block_from_details")}
        fake_details = types.SimpleNamespace(action="block", message="vetoed", modified_args={"x": 1})
        try:
            if saved.get("_get_pre_tool_call_directive_details") is not None:
                mod._get_pre_tool_call_directive_details = lambda tool_name, args, **kw: fake_details
            if saved.get("_resolve_block_from_details") is not None:
                mod._resolve_block_from_details = lambda details, tool_name, **kw: details.message
            block_msg, modified = self._fn(fx.get("tool_name") or "mytool", {})
            return "%s|%s" % (block_msg, sorted((modified or {}).keys()))
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
