"""twin for agent/skill_utils.py:get_external_skills_dirs."""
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
    PY_FN = "get_external_skills_dirs"
    C_FN = "get_external_skills_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("hermes_cli.config_backend")
        stub.config_exists = lambda path: False
        saved_be = sys.modules.get("hermes_cli.config_backend")
        saved_path = getattr(mod, "get_config_path", None)
        try:
            sys.modules["hermes_cli.config_backend"] = stub
            if saved_path is not None:
                mod.get_config_path = lambda: Path(tempfile.mkdtemp()) / "config.yaml"
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        finally:
            if saved_be is None:
                sys.modules.pop("hermes_cli.config_backend", None)
            else:
                sys.modules["hermes_cli.config_backend"] = saved_be
            if saved_path is not None:
                mod.get_config_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
