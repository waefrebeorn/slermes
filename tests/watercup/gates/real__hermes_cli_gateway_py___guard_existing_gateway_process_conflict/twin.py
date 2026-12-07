"""twin for hermes_cli/gateway.py:_guard_existing_gateway_process_conflict."""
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
    PY_FN = "_guard_existing_gateway_process_conflict"
    C_FN = "_guard_existing_gateway_process_conflict"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("gateway.status")
        stub.get_running_pid = lambda *a, **kw: fx.get("pid")
        stub._read_pid_record = lambda: None
        stub._pid_record_belongs_to_current_profile = lambda rec: True
        saved_mod = sys.modules.get("gateway.status")
        saved_sup = mod._running_under_gateway_supervisor
        lines = []
        saved_err = mod.print_error
        try:
            sys.modules["gateway.status"] = stub
            mod._running_under_gateway_supervisor = lambda: bool(fx.get("supervising"))
            mod.print_error = lambda msg: lines.append(str(msg))
            try:
                self._fn(replace=bool(fx.get("replace")))
                return "ok"
            except SystemExit as e:
                return "exit:%s|%s" % (e.code, lines[0] if lines else "")
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod._running_under_gateway_supervisor = saved_sup
            mod.print_error = saved_err

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
