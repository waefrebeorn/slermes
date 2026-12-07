"""twin for hermes_cli/observability/relay_shared_metrics.py:close_session."""
import contextvars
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
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "close_session"
    C_FN = "close_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "close_session" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._session = lambda event: None
        obj._close_unseen_segment = lambda sid: calls.append(sid)
        r = obj.close_session({})
        return "unseen:%d" % len(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
