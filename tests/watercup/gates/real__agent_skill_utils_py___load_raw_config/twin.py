"""twin for agent/skill_utils.py:_load_raw_config."""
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
    PY_FN = "_load_raw_config"
    C_FN = "_load_raw_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub_pol = types.ModuleType("agent.safe_worker_policy")
        stub_pol.worker_config_snapshot = lambda: {}
        stub_be = types.ModuleType("hermes_cli.config_backend")
        stub_be.config_exists = lambda path: False
        stub_be.read_config_doc = lambda path: {}
        saved_pol = sys.modules.get("agent.safe_worker_policy")
        saved_be = sys.modules.get("hermes_cli.config_backend")
        try:
            sys.modules["agent.safe_worker_policy"] = stub_pol
            sys.modules["hermes_cli.config_backend"] = stub_be
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if saved_pol is None:
                sys.modules.pop("agent.safe_worker_policy", None)
            else:
                sys.modules["agent.safe_worker_policy"] = saved_pol
            if saved_be is None:
                sys.modules.pop("hermes_cli.config_backend", None)
            else:
                sys.modules["hermes_cli.config_backend"] = saved_be

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
