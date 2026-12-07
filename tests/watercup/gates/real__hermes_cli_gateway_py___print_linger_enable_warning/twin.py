"""twin for hermes_cli/gateway.py:_print_linger_enable_warning."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_print_linger_enable_warning"
    C_FN = "_print_linger_enable_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        _buf = _io.StringIO()
        saved_bits = mod._systemd_cli_bits
        saved_name = mod.get_service_name
        try:
            mod._systemd_cli_bits = lambda system=False: (fx.get("sudo") or "", "", fx.get("user_flag") or "")
            mod.get_service_name = lambda: "hermes-gateway"
            with _cl.redirect_stdout(_buf):
                self._fn(fx.get("username") or "alice", fx.get("detail"), system=bool(fx.get("system")))
            return "|".join(_buf.getvalue().splitlines())
        finally:
            mod._systemd_cli_bits = saved_bits
            mod.get_service_name = saved_name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
