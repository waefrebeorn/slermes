"""twin for agent/skill_utils.py:display_skill_create_dir."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/skill_utils.py"
    PY_FN = "display_skill_create_dir"
    C_FN = "display_skill_create_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_constants")
        stub.display_hermes_home = lambda: "~/.hermes"
        saved_const = sys.modules.get("hermes_constants")
        saved_create = getattr(mod, "get_skill_create_dir", None)
        try:
            sys.modules["hermes_constants"] = stub
            if saved_create is not None:
                mod.get_skill_create_dir = lambda: None
            return str(self._fn())
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            else:
                sys.modules["hermes_constants"] = saved_const
            if saved_create is not None:
                mod.get_skill_create_dir = saved_create

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
