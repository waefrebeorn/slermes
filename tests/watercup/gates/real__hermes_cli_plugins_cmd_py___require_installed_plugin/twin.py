"""twin for hermes_cli/plugins_cmd.py:_require_installed_plugin."""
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
    PY_MODULE = "hermes_cli/plugins_cmd.py"
    PY_FN = "_require_installed_plugin"
    C_FN = "_require_installed_plugin"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_sanitize_plugin_name", "_fail"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        def _bad(name, plugins_dir, allow_subdir=False):
            raise ValueError("bad name")
        def _fail_raise(console, msg):
            raise SystemExit(1)
        console = types.SimpleNamespace(print=lambda *a, **kw: None)
        try:
            if "_sanitize_plugin_name" in saved:
                mod._sanitize_plugin_name = _bad
            if "_fail" in saved:
                mod._fail = _fail_raise
            try:
                r = self._fn(fx.get("name") or "nope", Path(tempfile.mkdtemp()), console)
                return "value:%s" % r
            except SystemExit as exc:
                return "exit:%s" % exc.code
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
