"""twin for gateway/hosted_room_driver.py:prune_published_terminal_tasks."""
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
    PY_FN = "prune_published_terminal_tasks"
    C_FN = "prune_published_terminal_tasks"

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
        repo = _Repo(7)
        store = types.SimpleNamespace(hosted_room_driver=repo)
        placement = types.SimpleNamespace(file="p")
        r = self._fn(store, placement=placement, room_id="r1", clock=lambda: 1000.0)
        kw = repo.calls[0][2]
        return "%s:%s:%s" % (r, kw.get("now"), kw.get("room_id"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
