"""twin for gateway/relay/adapter.py:_dm_top_level_threads_as_sessions."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_dm_top_level_threads_as_sessions"
    C_FN = "_dm_top_level_threads_as_sessions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._slack_flag = lambda knob, default: bool(fx.get("extra_bool"))
        return str(R._dm_top_level_threads_as_sessions())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
