"""twin for gateway/run.py:_approval_send_outcome."""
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
    PY_FN = "_approval_send_outcome"
    C_FN = "*gw_approval_outcome_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import concurrent.futures as _cf
        kind = fx.get("kind")
        if kind == 0:
            return self._fn(None, 0.0)
        fut = _cf.Future()
        if kind == 1:
            return self._fn(fut, 0.05)
        if kind == 2:
            fut.set_exception(RuntimeError("boom"))
            return self._fn(fut, 0.05)
        if kind == 3:
            fut.set_result(types.SimpleNamespace(success=True))
            return self._fn(fut, 0.05)
        if kind == 4:
            fut.set_result(types.SimpleNamespace(success=False, raw_response={"ambiguous": True, "error": "lost ack"}))
            return self._fn(fx.get("future_or_result"), 0.05) if False else self._fn(fut, 0.05)
        if kind == 5:
            fut.set_result(types.SimpleNamespace(success=False, error="relay egress declined", raw_response={"code": "egress_declined"}))
            return self._fn(fut, 0.05)
        fut.set_result(types.SimpleNamespace(success=False, error="nope"))
        return self._fn(fut, 0.05)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
