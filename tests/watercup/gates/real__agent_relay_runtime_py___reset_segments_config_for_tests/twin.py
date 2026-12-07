"""twin for agent/relay_runtime.py:_reset_segments_config_for_tests."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "_reset_segments_config_for_tests"
    C_FN = "_reset_segments_config_for_tests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lazy = mod._SEGMENTS_CONFIG
        saved = lazy._value
        try:
            lazy._value = {"primed": True}
            self._fn()
            return "reset" if lazy._value is None else "kept"
        finally:
            lazy._value = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
