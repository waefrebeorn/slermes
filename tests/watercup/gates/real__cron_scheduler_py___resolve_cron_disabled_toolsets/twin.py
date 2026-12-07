"""twin for cron/scheduler.py:_resolve_cron_disabled_toolsets."""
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
    PY_FN = "_resolve_cron_disabled_toolsets"
    C_FN = "_resolve_cron_disabled_toolsets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.skill_utils")
        stub.parse_config_string_list = lambda v: []
        saved_su = sys.modules.get("agent.skill_utils")
        try:
            sys.modules["agent.skill_utils"] = stub
            r = self._fn(fx.get("cfg") or {})
            return ",".join(str(x) for x in r)
        finally:
            if saved_su is None:
                sys.modules.pop("agent.skill_utils", None)
            else:
                sys.modules["agent.skill_utils"] = saved_su

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
