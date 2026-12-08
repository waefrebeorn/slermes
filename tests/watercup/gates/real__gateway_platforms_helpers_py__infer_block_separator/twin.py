"""twin for gateway/platforms/helpers.py:infer_block_separator."""
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/helpers.py"
    PY_FN = "infer_block_separator"
    C_FN = "infer_block_separator"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return repr(self._fn(fx.get("prev") or "a", fx.get("next") or "b"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
