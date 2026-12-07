"""twin for hermes_cli/observability/relay_shared_metrics.py:_end_pending_model_calls."""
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
    PY_FN = "_end_pending_model_calls"
    C_FN = "_end_pending_model_calls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_end_pending_model_calls" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        session = types.SimpleNamespace(model_calls={})
        obj._end_pending_model_calls(session, {})
        return "empty:%d" % len(session.model_calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
