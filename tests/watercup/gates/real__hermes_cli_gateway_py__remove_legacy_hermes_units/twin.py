"""twin for hermes_cli/gateway.py:remove_legacy_hermes_units."""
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
    PY_FN = "remove_legacy_hermes_units"
    C_FN = "remove_legacy_hermes_units"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import io as _io
        import contextlib as _cl
        import tempfile
        td = Path(tempfile.mkdtemp())
        unit = td / "hermes.service"
        legacy = []
        if fx.get("legacy"):
            unit.write_text("x")
            legacy = [("hermes.service", unit, False)]
        saved_find = mod._find_legacy_hermes_units
        saved_prompt = mod.prompt_yes_no
        saved_run = mod._run_systemctl
        saved_label = mod._service_scope_label
        saved_warn = mod.print_warning
        saved_info = mod.print_info
        saved_success = mod.print_success
        _buf = _io.StringIO()
        def _emit(msg):
            _buf.write(str(msg) + "\n")
        try:
            mod._find_legacy_hermes_units = lambda: list(legacy)
            mod.prompt_yes_no = lambda q, default=True: bool(fx.get("prompt_yes"))
            mod._run_systemctl = lambda args, system=False, **kw: types.SimpleNamespace(returncode=0)
            mod._service_scope_label = lambda is_system=False: "system" if is_system else "user"
            mod.print_warning = _emit
            mod.print_info = _emit
            mod.print_success = _emit
            with _cl.redirect_stdout(_buf):
                removed, remaining = self._fn(interactive=True, dry_run=bool(fx.get("dry_run")))
            out = _buf.getvalue().replace("hermes gateway migrate-legacy", "slermes gateway migrate-legacy")
            out = out.replace(str(unit), "hermes.service").replace(str(unit).replace("\\", "/"), "hermes.service")
            return "%s|%s|%s" % ("|".join(out.splitlines()), removed, len(remaining))
        finally:
            mod._find_legacy_hermes_units = saved_find
            mod.prompt_yes_no = saved_prompt
            mod._run_systemctl = saved_run
            mod._service_scope_label = saved_label
            mod.print_warning = saved_warn
            mod.print_info = saved_info
            mod.print_success = saved_success

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
