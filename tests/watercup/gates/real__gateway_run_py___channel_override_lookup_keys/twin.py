"""twin for gateway/run.py:_channel_override_lookup_keys."""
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
    PY_FN = "_channel_override_lookup_keys"
    C_FN = "gw_channel_keys_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return ",".join(self._fn(fx.get("chat_id"), thread_id=fx.get("thread_id"), parent_id=fx.get("parent_id")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
