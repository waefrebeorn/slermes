"""twin for cron/scheduler.py:_worktree_maintenance_repos."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_worktree_maintenance_repos"
    C_FN = "_worktree_maintenance_repos"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        reg_stub = types.ModuleType("hermes_cli.worktree_registry")
        reg_stub.registered_repos = lambda: []
        saved_reg = sys.modules.get("hermes_cli.worktree_registry")
        saved_root = getattr(mod, "project_root_str", None)
        try:
            sys.modules["hermes_cli.worktree_registry"] = reg_stub
            if saved_root is not None:
                mod.project_root_str = lambda: str(td)
            r = self._fn()
            return ",".join(str(x) for x in r) if r else "empty"
        finally:
            if saved_reg is None:
                sys.modules.pop("hermes_cli.worktree_registry", None)
            else:
                sys.modules["hermes_cli.worktree_registry"] = saved_reg
            if saved_root is not None:
                mod.project_root_str = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
