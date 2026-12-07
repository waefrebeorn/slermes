"""twin for hermes_cli/gateway_windows.py:start."""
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
    PY_FN = "start"
    C_FN = "start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved = {k: getattr(mod, k, None) for k in ("_print_start_attestation_warning", "_gateway_pids", "_report_already_running")}
        try:
            if saved.get("_print_start_attestation_warning") is not None:
                mod._print_start_attestation_warning = lambda: None
            if saved.get("_gateway_pids") is not None:
                mod._gateway_pids = lambda: list(fx.get("pids") or [])
            if saved.get("_report_already_running") is not None:
                mod._report_already_running = lambda pids: calls.append(list(pids))
            self._fn()
            return "already:%s" % (calls[0][0] if calls and calls[0] else "none")
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
