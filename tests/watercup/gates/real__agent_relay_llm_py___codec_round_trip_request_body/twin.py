"""twin for agent/relay_llm.py:_codec_round_trip_request_body."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_llm.py"
    PY_FN = "_codec_round_trip_request_body"
    C_FN = "_codec_round_trip_request_body"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = {}
        if hasattr(mod, "_codec"):
            saved["_codec"] = getattr(mod, "_codec")
        if hasattr(mod, "_provider_request_body"):
            saved["_provider_request_body"] = getattr(mod, "_provider_request_body")
        try:
            if "_codec" in saved:
                mod._codec = lambda relay, metadata: None
            if "_provider_request_body" in saved:
                mod._provider_request_body = lambda body, metadata: {"b": 1}
            r = self._fn(types.SimpleNamespace(), types.SimpleNamespace(), relay_request_body={}, metadata=None)
            return "count:%d" % len(r) if isinstance(r, dict) else "None" if r is None else str(r)
        finally:
            for _n, _v in saved.items():
                setattr(mod, _n, _v)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
