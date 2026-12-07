"""twin for hermes_cli/gateway_windows.py:_print_deep_probes."""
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
    PY_FN = "_print_deep_probes"
    C_FN = "_print_deep_probes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved = {k: getattr(mod, k, None) for k in ("_hermes_home", "_probe_running_pid", "_probe_pid_file", "_probe_lock_file", "_probe_pid_exists", "_probe_state_file", "_probe_exit_diag")}
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        try:
            if saved.get("_hermes_home") is not None:
                mod._hermes_home = lambda: td
            for _k in ("_probe_lock_file", "_probe_pid_exists", "_probe_state_file", "_probe_exit_diag"):
                if saved.get(_k) is not None:
                    setattr(mod, _k, lambda *a, **kw: None)
            if saved.get("_probe_running_pid") is not None:
                mod._probe_running_pid = lambda: None
            if saved.get("_probe_pid_file") is not None:
                mod._probe_pid_file = lambda path: None
            with _cl.redirect_stdout(_buf):
                self._fn()
            return "probes" if "Deep probes:" in _buf.getvalue() else "other"
        finally:
            for _k, _v in saved.items():
                if _v is not None:
                    setattr(mod, _k, _v)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
