"""twin for hermes_cli/observability/relay_shared_metrics.py:_existing_model_call_key."""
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
    PY_FN = "_existing_model_call_key"
    C_FN = "_existing_model_call_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_existing_model_call_key" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        session = types.SimpleNamespace(model_calls={})
        r = owner_cls._existing_model_call_key(session, {})
        return "None" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
