"""twin for gateway/hosted_room_driver.py:acquire_lease."""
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
    PY_FN = "acquire_lease"
    C_FN = "acquire_lease"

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
        repo = _Repo(types.SimpleNamespace(room_id="r1", lease_generation=3))
        store = types.SimpleNamespace(hosted_room_driver=repo)
        r = self._fn(store, placement=placement, room_id="r1", gateway_id="g1", authority_epoch=2, process_generation="pg1", ttl_seconds=30, clock=clock)
        kw = repo.calls[0][2]
        return "%s:%s:%s:%s:%s" % (r.room_id, r.lease_generation, kw.get("now"), kw.get("ttl_seconds"), kw.get("authority_epoch"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
