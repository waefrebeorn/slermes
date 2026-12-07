"""twin for tools/terminal_tool.py:_handle_terminal."""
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
    PY_FN = "_handle_terminal"
    C_FN = "_handle_terminal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.terminal_approval_batch")
        stub.validate_prepared_terminal = lambda args: None
        saved = sys.modules.get("agent.terminal_approval_batch")
        try:
            sys.modules["agent.terminal_approval_batch"] = stub
            try:
                r = self._fn(fx.get("args") or {"code": "x"})
                return "value:%s" % str(r)[:40]
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is None:
                sys.modules.pop("agent.terminal_approval_batch", None)
            else:
                sys.modules["agent.terminal_approval_batch"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
