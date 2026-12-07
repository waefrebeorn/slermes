"""twin for agent/chat_completion_helpers.py:_dispatch_nonstreaming_api_request."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_dispatch_nonstreaming_api_request"
    C_FN = "_dispatch_nonstreaming_api_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        class _Client:
            pass
        def _make_client(reason, kind=None):
            calls.append((reason, kind))
            return _Client()
        agent = types.SimpleNamespace(api_mode="chat_completions")
        saved_create = getattr(agent, "client", None)
        try:
            r = self._fn(agent, {"model": "m1"}, make_client=_make_client)
            return "ok:%s" % (calls[0][0] if calls else "none")
        except Exception as exc:
            return "exc:%s:%s" % (type(exc).__name__, calls[0][0] if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
