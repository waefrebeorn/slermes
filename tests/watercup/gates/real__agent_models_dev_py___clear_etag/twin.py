"""twin for agent/models_dev.py:_clear_etag."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_clear_etag"
    C_FN = "_clear_etag"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp()) / "etag.txt"
        saved_ep = getattr(mod, "_get_etag_path", None)
        try:
            if saved_ep is not None:
                mod._get_etag_path = lambda: td
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_ep is not None:
                mod._get_etag_path = saved_ep

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
