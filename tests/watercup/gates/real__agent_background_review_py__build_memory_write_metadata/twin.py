"""twin for agent/background_review.py:build_memory_write_metadata."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/background_review.py"
    PY_FN = "build_memory_write_metadata"
    C_FN = "build_memory_write_metadata"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        # Strengthened: the generated twin fixed the agent and
        # rendered only the key count. Materialize agent attrs
        # and kwargs from the fixture; render k=v pairs in
        # insertion order.
        adict = fx.get("agent") if isinstance(fx.get("agent"), dict) else {}
        agent = types.SimpleNamespace(
            session_id=adict.get("session_id", "s"),
            _parent_session_id=adict.get("_parent_session_id", "p"),
            platform=adict.get("platform", "cli"),
        )
        if "_memory_write_origin" in adict:
            agent._memory_write_origin = adict.get("_memory_write_origin")
        if "_memory_write_context" in adict:
            agent._memory_write_context = adict.get("_memory_write_context")
        try:
            r = self._fn(agent,
                         write_origin=fx.get("write_origin"),
                         execution_context=fx.get("execution_context"),
                         task_id=fx.get("task_id"),
                         tool_call_id=fx.get("tool_call_id"))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        return "|".join("%s=%s" % (k, v) for k, v in r.items())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
