"""twin for gateway/hosted_room_driver.py:recover_room."""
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
    PY_FN = "recover_room"
    C_FN = "recover_room"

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
        lease = types.SimpleNamespace(room_id="r1", lease_generation=3)
        ret = types.SimpleNamespace(queued=[types.SimpleNamespace(room_id="r1")], indeterminate=[])
        repo = _Repo(ret)
        store = types.SimpleNamespace(hosted_room_driver=repo)
        r = self._fn(store, lease, placement=placement, clock=clock)
        return "%d:%d:%s" % (len(r["queued"]), len(r["indeterminate"]), repo.calls[0][2].get("now"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
