"""twin for gateway/run.py:_init_cached_agent_for_turn."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_init_cached_agent_for_turn"
    C_FN = "gw_init_cached_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        agent = types.SimpleNamespace(_last_activity_ts=1.0, _last_activity_desc="old", _last_activity_provenance="OLD", _api_call_count=9)
        if fx.get("has_flush"):
            agent._last_flushed_db_idx = 42
        mod.GatewayRunner._init_cached_agent_for_turn(agent, int(fx.get("depth") or 0))
        if int(fx.get("depth") or 0) == 0:
            return "reset|%s|%s|%s|count0" % (agent._last_activity_desc, str(agent._last_activity_provenance).split(".")[-1], getattr(agent, "_last_flushed_db_idx", -1))
        return "kept|count0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
