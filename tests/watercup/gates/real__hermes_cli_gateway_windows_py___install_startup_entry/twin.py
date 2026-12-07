"""twin for hermes_cli/gateway_windows.py:_install_startup_entry."""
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
    PY_FN = "_install_startup_entry"
    C_FN = "_install_startup_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        entry = td / "startup" / "gw.vbs"
        mod = self._mod
        saved = {k: getattr(mod, k, None) for k in ("get_startup_entry_path", "_atomic_write", "_legacy_startup_entry_path", "_startup_staging_path", "_build_startup_launcher")}
        try:
            if saved.get("get_startup_entry_path") is not None:
                mod.get_startup_entry_path = lambda: entry
            if saved.get("_startup_staging_path") is not None:
                mod._startup_staging_path = lambda: td / "startup" / "gw.tmp"
            if saved.get("_legacy_startup_entry_path") is not None:
                mod._legacy_startup_entry_path = lambda: td / "legacy.cmd"
            if saved.get("_build_startup_launcher") is not None:
                mod._build_startup_launcher = lambda sp: "launcher-text"
            if saved.get("_atomic_write") is not None:
                mod._atomic_write = lambda path, text, staging, encoding=None: path.write_text(text, encoding=encoding or "utf-8")
            r = self._fn(td / "gateway.cmd")
            return "%s|%s" % (r.name, entry.exists())
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
