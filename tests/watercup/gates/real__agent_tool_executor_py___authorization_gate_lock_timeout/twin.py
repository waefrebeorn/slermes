"""twin for agent/tool_executor.py:_authorization_gate_lock_timeout."""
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
    PY_MODULE = "agent/tool_executor.py"
    PY_FN = "_authorization_gate_lock_timeout"
    C_FN = "_authorization_gate_lock_timeout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        hw_mod = None
        try:
            import tools.approval_human_wait as _hw
            hw_mod = _hw
            saved = getattr(_hw, "human_wait_ceiling", None)
            if saved is not None:
                _hw.human_wait_ceiling = lambda: 300.0
        except Exception:
            pass
        try:
            r = self._fn()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if hw_mod is not None and saved is not None:
                hw_mod.human_wait_ceiling = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
