"""twin for hermes_cli/gateway.py:print_legacy_unit_warning."""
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
    PY_FN = "print_legacy_unit_warning"
    C_FN = "print_legacy_unit_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lines = []
        legacy = [(e.get("name") or "hermes.service", Path(e.get("path") or ""), bool(e.get("is_system"))) for e in (fx.get("legacy") or [])]
        saved_find = mod._find_legacy_hermes_units
        saved_warn = mod.print_warning
        saved_info = mod.print_info
        saved_label = mod._service_scope_label
        try:
            mod._find_legacy_hermes_units = lambda: list(legacy)
            mod.print_warning = lambda msg: lines.append(str(msg))
            mod.print_info = lambda msg: lines.append(str(msg))
            mod._service_scope_label = lambda system=False: "system" if system else "user"
            self._fn()
            out = "|".join(lines).replace("hermes gateway migrate-legacy", "slermes gateway migrate-legacy")
            return out
        finally:
            mod._find_legacy_hermes_units = saved_find
            mod.print_warning = saved_warn
            mod.print_info = saved_info
            mod._service_scope_label = saved_label

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
