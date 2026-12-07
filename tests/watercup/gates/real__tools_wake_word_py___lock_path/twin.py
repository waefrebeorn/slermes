"""twin for speech/wake_word/listener.py:_lock_path."""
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
    PY_FN = "_lock_path"
    C_FN = "_lock_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        stub = types.ModuleType("hermes_constants")
        stub.get_default_hermes_root = lambda: td
        saved_const = sys.modules.get("hermes_constants")
        had_fn = saved_const is not None and hasattr(saved_const, "get_default_hermes_root")
        saved_fn = getattr(saved_const, "get_default_hermes_root", None) if had_fn else None
        try:
            if saved_const is None:
                sys.modules["hermes_constants"] = stub
            elif had_fn:
                saved_const.get_default_hermes_root = stub.get_default_hermes_root
            r = str(self._fn()).replace("\\", "/")
            return "ok" if r.endswith("runtime/wake-word.lock") else "other:%s" % r
        finally:
            if saved_const is None:
                sys.modules.pop("hermes_constants", None)
            elif had_fn:
                saved_const.get_default_hermes_root = saved_fn

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
