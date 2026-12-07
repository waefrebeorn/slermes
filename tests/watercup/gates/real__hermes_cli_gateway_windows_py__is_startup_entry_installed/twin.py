"""twin for hermes_cli/gateway_windows.py:is_startup_entry_installed."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "is_startup_entry_installed"
    C_FN = "is_startup_entry_installed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        entry = td / "gw.vbs"
        legacy = td / "gw.cmd"
        if fx.get("entry_exists"):
            entry.write_text("x")
        if fx.get("legacy_exists"):
            legacy.write_text("x")
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("get_startup_entry_path", "_legacy_startup_entry_path")}
        try:
            if saved.get("get_startup_entry_path") is not None:
                mod.get_startup_entry_path = lambda: entry
            if saved.get("_legacy_startup_entry_path") is not None:
                mod._legacy_startup_entry_path = lambda: legacy
            return str(self._fn())
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
