"""twin for hermes_cli/gateway_windows.py:_write_start_attestation."""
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
    PY_FN = "_write_start_attestation"
    C_FN = "_write_start_attestation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        mod = self._mod
        saved_home = getattr(mod, "_hermes_home", None)
        pi_stub = types.ModuleType("hermes_cli.process_identity")
        pi_stub._process_create_time = lambda pid: 1.5
        saved_pi = sys.modules.get("hermes_cli.process_identity")
        try:
            sys.modules["hermes_cli.process_identity"] = pi_stub
            if saved_home is not None:
                mod._hermes_home = lambda: td
            self._fn(list(fx.get("pids") or [4242]), fx.get("via") or "test")
            path = self._mod._start_attestation_path(td)
            data = json.loads(path.read_text()) if path.exists() else {}
            return "%s|%s" % (data.get("pids"), data.get("via"))
        finally:
            if saved_pi is None:
                sys.modules.pop("hermes_cli.process_identity", None)
            else:
                sys.modules["hermes_cli.process_identity"] = saved_pi
            if saved_home is not None:
                mod._hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
