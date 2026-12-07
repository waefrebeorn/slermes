"""twin for hermes_cli/gateway.py:_print_systemd_start_limit_wait."""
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
    PY_FN = "_print_systemd_start_limit_wait"
    C_FN = "_print_systemd_start_limit_wait"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        _buf = _io.StringIO()
        saved_name = mod.get_service_name
        saved_label = mod._service_scope_label
        saved_bits = mod._systemd_cli_bits
        try:
            mod.get_service_name = lambda: "hermes-gateway"
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            mod._systemd_cli_bits = lambda system=False: (fx.get("sudo") or "", fx.get("scope_flag") or "", fx.get("user_flag") or "")
            with _cl.redirect_stdout(_buf):
                self._fn(system=bool(fx.get("system")))
            out = _buf.getvalue().replace("hermes gateway restart", "slermes gateway restart")
            return "|".join(out.splitlines())
        finally:
            mod.get_service_name = saved_name
            mod._service_scope_label = saved_label
            mod._systemd_cli_bits = saved_bits

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
