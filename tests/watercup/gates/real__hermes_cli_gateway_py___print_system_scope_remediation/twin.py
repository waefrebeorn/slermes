"""twin for hermes_cli/gateway.py:_print_system_scope_remediation."""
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
    PY_FN = "_print_system_scope_remediation"
    C_FN = "_print_system_scope_remediation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lines = []
        saved_warn = mod.print_warning
        saved_info = mod.print_info
        saved_name = mod.get_service_name
        try:
            mod.print_warning = lambda msg: lines.append(str(msg))
            mod.print_info = lambda msg: lines.append(str(msg))
            mod.get_service_name = lambda: "hermes-gateway"
            self._fn(fx.get("action") or "restart")
            out = "|".join(lines).replace("hermes gateway", "slermes gateway")
            return out
        finally:
            mod.print_warning = saved_warn
            mod.print_info = saved_info
            mod.get_service_name = saved_name

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
