"""twin for agent/background_review.py:load_background_review_settings."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/background_review.py"
    PY_FN = "load_background_review_settings"
    C_FN = "load_background_review_settings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        swp_mod = None
        try:
            import agent.safe_worker_policy as _swp
            swp_mod = _swp
            saved = getattr(_swp, "safe_worker_enabled", None)
            if saved is not None:
                _swp.safe_worker_enabled = lambda: True
        except Exception:
            pass
        try:
            r = self._fn()
            return str(r[0]) if isinstance(r, tuple) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if swp_mod is not None and saved is not None:
                swp_mod.safe_worker_enabled = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
