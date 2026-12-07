"""twin for gateway/relay/adapter.py:supports_native_task_cards."""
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
    PY_FN = "supports_native_task_cards"
    C_FN = "supports_native_task_cards"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        R.descriptor = types.SimpleNamespace(supported_ops=fx.get("supported_ops"))
        return "1" if R.supports_native_task_cards() else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
