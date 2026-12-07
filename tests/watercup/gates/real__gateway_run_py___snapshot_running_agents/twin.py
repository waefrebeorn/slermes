"""twin for gateway/run.py:_snapshot_running_agents."""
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
    PY_FN = "_snapshot_running_agents"
    C_FN = "gw_running_items_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        entries = fx.get("entries") or []
        def _agent(tag, sentinel=False):
            if sentinel:
                return mod._AGENT_PENDING_SENTINEL
            return types.SimpleNamespace(tag=tag) if tag else None
        smap = {}
        for e in entries:
            smap[e.get("key")] = types.SimpleNamespace(turn=types.SimpleNamespace(agent=_agent(e.get("tag"), bool(e.get("sentinel")))))
        R._sessions_map = lambda: dict(smap)
        R._peek_session_state = lambda k: smap.get(k)
        R._restart_requested = bool(fx.get("restart"))
        snap = R._snapshot_running_agents()
        return ",".join("%s=%s" % (k, getattr(v, "tag", "?")) for k, v in snap.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
