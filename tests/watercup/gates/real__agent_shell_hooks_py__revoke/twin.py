"""twin for agent/shell_hooks.py:revoke."""
import contextlib
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/shell_hooks.py"
    PY_FN = "revoke"
    C_FN = "revoke"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _td = tempfile.mkdtemp()
        _target = Path(_td) / "shell-hooks-allowlist.json"
        _target.write_text(json.dumps({"approvals": []}), encoding="utf-8")
        mod = self._mod
        saved = getattr(mod, "allowlist_path", None)
        try:
            if saved is not None:
                mod.allowlist_path = lambda: _target
            return str(self._fn(fx.get("command") or "c"))
        finally:
            if saved is not None:
                mod.allowlist_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
