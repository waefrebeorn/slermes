"""twin for hermes_cli/cli_commands_mixin.py:_save_write_approval."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_save_write_approval"
    C_FN = "_save_write_approval"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_save_write_approval" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_save = getattr(mod, "_save", None)
        calls = []
        obj = object.__new__(owner_cls)
        try:
            if saved_save is not None:
                mod._save = lambda *a, **kw: calls.append(a)
            obj._save_write_approval(fx.get("subsystem") or "skills", bool(fx.get("enabled", True)))
            return str(calls[0][0]) if calls else "none"
        finally:
            if saved_save is not None:
                mod._save = saved_save

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
