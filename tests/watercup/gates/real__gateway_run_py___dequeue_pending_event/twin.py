"""twin for gateway/run.py:_dequeue_pending_event."""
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
    PY_FN = "_dequeue_pending_event"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Adapter:
            def get_pending_message(self, key):
                return fx.get("event")
        r = self._fn(_Adapter(), fx.get("key") or "k")
        return "none" if r is None else json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
