"""twin for agent/relay_runtime.py:unregister_subagent."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "unregister_subagent"
    C_FN = "unregister_subagent"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "unregister_subagent" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        calls = []
        obj = object.__new__(owner_cls)
        obj.close_session = lambda event: calls.append(event.get("session_id"))
        obj._sessions_lock = _th.Lock()
        obj._subagent_parents = {"child1": "parent1"}
        obj._subagent_parent_handles = {"child1": "h"}
        obj.unregister_subagent({"child_session_id": fx.get("child_session_id") or "child1"})
        return "%s|%s" % (",".join(str(c) for c in calls), len(obj._subagent_parents))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
