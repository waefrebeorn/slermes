"""twin for gateway/relay/adapter.py:_effective_reply_in_thread."""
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
    PY_FN = "_effective_reply_in_thread"
    C_FN = "_effective_reply_in_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R._slack_flag = lambda knob, default: bool(fx.get("extra_bool"))
        return str(R._effective_reply_in_thread())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
