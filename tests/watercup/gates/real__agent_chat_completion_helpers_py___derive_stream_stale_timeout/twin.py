"""twin for agent/chat_completion_helpers.py:_derive_stream_stale_timeout."""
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
    PY_FN = "_derive_stream_stale_timeout"
    C_FN = "_derive_stream_stale_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cloud = getattr(mod, "_cloud_stale_timeout_for", None)
        agent = types.SimpleNamespace()
        try:
            if saved_cloud is not None:
                mod._cloud_stale_timeout_for = lambda a, kw: 42.0
            return str(self._fn(agent, {}))
        finally:
            if saved_cloud is not None:
                mod._cloud_stale_timeout_for = saved_cloud

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
