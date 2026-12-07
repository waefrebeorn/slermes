"""twin for hermes_cli/plugins_cmd.py:plugins_command."""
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
    PY_FN = "plugins_command"
    C_FN = "plugins_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        for _n in ("_console", "_fail"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        def _fail_raise(console, msg):
            raise SystemExit(1)
        args = types.SimpleNamespace(plugins_action=fx.get("action") or "nope")
        try:
            if "_console" in saved:
                mod._console = lambda: types.SimpleNamespace(print=lambda *a, **kw: None)
            if "_fail" in saved:
                mod._fail = _fail_raise
            try:
                r = self._fn(args)
                return "returned" if r is None else "value"
            except SystemExit as exc:
                return "exit:%s" % exc.code
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
