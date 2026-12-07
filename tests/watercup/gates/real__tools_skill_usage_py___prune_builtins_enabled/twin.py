"""twin for tools/skill_usage.py:_prune_builtins_enabled."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/skill_usage.py"
    PY_FN = "_prune_builtins_enabled"
    C_FN = "_prune_builtins_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config = lambda: fx.get("config") or {"curator": {"prune_builtins": True}}
        saved_cfg = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.config"] = stub
            return str(self._fn())
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
