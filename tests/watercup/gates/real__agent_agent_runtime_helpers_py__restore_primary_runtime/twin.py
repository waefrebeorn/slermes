"""twin for agent/agent_runtime_helpers.py:restore_primary_runtime."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "restore_primary_runtime"
    C_FN = "restore_primary_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        stub = types.ModuleType("agent.agent_runtime_credentials")
        calls = []
        stub._revert_credential_rotation = lambda a: calls.append(1)
        saved_arc = sys.modules.get("agent.agent_runtime_credentials")
        agent = types.SimpleNamespace(_fallback_activated=False, _fallback_index=3)
        try:
            sys.modules["agent.agent_runtime_credentials"] = stub
            r = self._fn(agent)
            return "%s|%s|%d" % (r, agent._fallback_index, len(calls))
        finally:
            if saved_arc is None:
                sys.modules.pop("agent.agent_runtime_credentials", None)
            else:
                sys.modules["agent.agent_runtime_credentials"] = saved_arc

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
