"""twin for agent/chat_completion_helpers.py:_join_worker_for_relay_teardown."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_join_worker_for_relay_teardown"
    C_FN = "_join_worker_for_relay_teardown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.relay_runtime")
        stub.get_runtime = lambda create=False: None
        saved_rr = sys.modules.get("agent.relay_runtime")
        joins = []
        worker = types.SimpleNamespace(join=lambda timeout=None: joins.append(timeout))
        try:
            sys.modules["agent.relay_runtime"] = stub
            r = self._fn(worker, label=fx.get("label") or "w")
            return "returned|%d" % len(joins)
        finally:
            if saved_rr is None:
                sys.modules.pop("agent.relay_runtime", None)
            else:
                sys.modules["agent.relay_runtime"] = saved_rr

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
