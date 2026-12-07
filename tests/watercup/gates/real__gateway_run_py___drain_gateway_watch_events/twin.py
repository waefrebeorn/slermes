"""twin for gateway/run.py:_drain_gateway_watch_events."""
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
    PY_FN = "_drain_gateway_watch_events"
    C_FN = "*gw_drain_watch_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import queue as _q
        import tools.environments.sandbox_scope as _ss
        q = _q.Queue()
        vis = {i: bool(e.get("visible", True)) for i, e in enumerate(fx.get("events") or [])}
        counter = [0]
        def _visible(evt):
            i = counter[0]
            counter[0] += 1
            return vis.get(i, True)
        saved = _ss.event_visible
        try:
            _ss.event_visible = _visible
            for e in fx.get("events") or []:
                q.put({k: v for k, v in e.items() if k != "visible"})
            r = self._fn(q)
            requeued = q.qsize()
            return json.dumps(r) + "|requeued=%d" % requeued
        finally:
            _ss.event_visible = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
