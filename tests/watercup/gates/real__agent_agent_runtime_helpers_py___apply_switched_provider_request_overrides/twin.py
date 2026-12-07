"""twin for agent/agent_runtime_helpers.py:_apply_switched_provider_request_overrides."""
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
    PY_FN = "_apply_switched_provider_request_overrides"
    C_FN = "_apply_switched_provider_request_overrides"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_custom_providers=[], request_overrides=dict(fx.get("overrides") or {"extra_body": {"x": 1}, "service_tier": "fast"}), base_url="https://x.example", model="m1")
        try:
            self._fn(agent, fx.get("new_provider") or "nous")
            ov = agent.request_overrides or {}
            return "extra:%s|tier:%s" % ("extra_body" in ov, ov.get("service_tier"))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
