"""twin for speech/wake_word/listener.py:_acquire_machine_lock."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_acquire_machine_lock"
    C_FN = "_acquire_machine_lock"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        handle = self._fn(td / "mic.lock")
        ok = handle is not None
        try:
            handle.close()
        except Exception:
            pass
        return "acquired" if ok else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
