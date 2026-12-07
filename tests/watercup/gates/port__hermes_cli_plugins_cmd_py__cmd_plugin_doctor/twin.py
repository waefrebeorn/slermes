"""twin for hermes_cli/plugins_cmd.py:cmd_plugin_doctor."""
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
    PY_FN = "cmd_plugin_doctor"
    C_FN = "cmd_plugin_doctor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        printed = []
        fake_console = types.SimpleNamespace(print=lambda *a, **kw: printed.append(" ".join(str(x) for x in a)))
        report = types.SimpleNamespace(format_text=lambda: "report-ok", ok=True)
        stub = types.ModuleType("hermes_cli.plugin_dev")
        stub.doctor_plugin = lambda target: report
        saved_dev = sys.modules.get("hermes_cli.plugin_dev")
        saved_console = getattr(mod, "_console", None)
        try:
            sys.modules["hermes_cli.plugin_dev"] = stub
            if saved_console is not None:
                mod._console = lambda: fake_console
            r = self._fn(fx.get("target") or ".")
            return printed[0] if printed else "returned" if r is None else "value"
        finally:
            if saved_dev is None:
                sys.modules.pop("hermes_cli.plugin_dev", None)
            else:
                sys.modules["hermes_cli.plugin_dev"] = saved_dev
            if saved_console is not None:
                mod._console = saved_console

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
