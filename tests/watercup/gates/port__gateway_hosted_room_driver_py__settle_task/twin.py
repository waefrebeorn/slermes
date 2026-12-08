"""twin for gateway/hosted_room_driver.py:settle_task."""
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
    PY_MODULE = "gateway/hosted_room_driver.py"
    PY_FN = "settle_task"
    C_FN = "settle_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Repo:
            def __init__(self, ret):
                self.ret = ret
                self.calls = []
            def __getattr__(self, name):
                def _fn(*a, **kw):
                    self.calls.append((name, a, kw))
                    return self.ret
                return _fn
        clock = lambda: 1000.0
        placement = types.SimpleNamespace(file="p")
        identity = types.SimpleNamespace(room_id="r1")
        lease = types.SimpleNamespace(room_id="r1", lease_generation=3)
        attempt = types.SimpleNamespace(identity=identity, lease=lease)
        repo = _Repo({"status": "settled"})
        store = types.SimpleNamespace(hosted_room_driver=repo)
        r = self._fn(store, attempt, placement=placement, settlement_id="s1", status="settled", result={"ok": True}, clock=clock)
        kw = repo.calls[0][2]
        return "%s:%s:%s" % (r.get("status"), kw.get("settlement_id"), kw.get("now"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
