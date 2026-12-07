"""twin for hermes_cli/kanban.py:_cmd_specify."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_cmd_specify"
    C_FN = "_cmd_specify"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        stub = types.ModuleType("hermes_cli.kanban_specify")
        stub.specify_task = lambda tid, author=None: {"ok": True}
        saved_spec = sys.modules.get("hermes_cli.kanban_specify")
        saved_sweep = getattr(mod, "_run_triage_sweep", None)
        try:
            sys.modules["hermes_cli.kanban_specify"] = stub
            if saved_sweep is not None:
                mod._run_triage_sweep = lambda args, verb, m, run_one, jk, jf, okline: calls.append(verb) or 0
            r = self._fn(types.SimpleNamespace(task_id=fx.get("task_id") or "t1"))
            return str(r)
        finally:
            if saved_spec is None:
                sys.modules.pop("hermes_cli.kanban_specify", None)
            else:
                sys.modules["hermes_cli.kanban_specify"] = saved_spec
            if saved_sweep is not None:
                mod._run_triage_sweep = saved_sweep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
