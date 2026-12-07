"""twin for hermes_cli/plugins_cmd.py:cmd_disable."""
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
    PY_FN = "cmd_disable"
    C_FN = "cmd_disable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        printed = []
        fake_console = types.SimpleNamespace(print=lambda *a, **kw: printed.append(" ".join(str(x) for x in a)))
        saved = {}
        for _n in ("_console", "_fail", "_resolve_plugin_key", "_unknown_plugin_message", "_resolve_plugin_key_and_source"):
            if hasattr(mod, _n):
                saved[_n] = getattr(mod, _n)
        try:
            if "_console" in saved:
                mod._console = lambda: fake_console
            pass
            def _fail_raise(console, msg):
                raise SystemExit(1)
            mod._fail = _fail_raise
            if "_unknown_plugin_message" in saved:
                mod._unknown_plugin_message = lambda name: "unknown"
            if "_resolve_plugin_key_and_source" in saved:
                mod._resolve_plugin_key_and_source = lambda name: None
            if "_resolve_plugin_key" in saved:
                mod._resolve_plugin_key = lambda name: None
            try:
                r = self._fn(fx.get("name") or "nope-plugin")
            except SystemExit as exc:
                return "exit:%s" % exc.code
            return printed[0] if printed else "returned" if r is None else "value"
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
