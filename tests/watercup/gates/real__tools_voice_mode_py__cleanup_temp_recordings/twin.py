"""twin for speech/voice/mode.py:cleanup_temp_recordings."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "cleanup_temp_recordings"
    C_FN = "cleanup_temp_recordings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import utils as _u
        saved = getattr(_u, "unlink_files_older_than", None)
        if saved is None:
            return "noutil"
        _u.unlink_files_older_than = lambda d, pat, age: 0
        try:
            return str(self._fn())
        finally:
            _u.unlink_files_older_than = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
