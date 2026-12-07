"""twin for hermes_cli/kanban_db.py:_pid_alive."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db.py"
    PY_FN = "_pid_alive"
    C_FN = "_pid_alive"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        fn = getattr(self._mod, "_pid_alive", None)
        if fn is None:
            from hermes_cli.kanban_db_dispatch import _pid_alive as fn
        stub = types.ModuleType("gateway.status")
        stub._pid_exists = lambda pid: bool(fx.get("alive"))
        saved_gs = sys.modules.get("gateway.status")
        try:
            sys.modules["gateway.status"] = stub
            pid = os.getpid() if fx.get("alive") else fx.get("pid")
            return str(fn(pid))
        finally:
            if saved_gs is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_gs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
