"""twin for agent/auxiliary_client.py:_aux_thread_local_hook."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_aux_thread_local_hook"
    C_FN = "auxc_thread_local_hook_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        local = types.SimpleNamespace()
        if fx.get("prev_present"):
            local.hook = lambda: None
        new_hook = (lambda: None) if fx.get("new_present") else (42 if fx.get("new_callable") is False else None)
        if fx.get("new_callable") and not fx.get("new_present"):
            new_hook = lambda: None
        with self._fn(local, new_hook):
            inside = 1 if getattr(local, "hook", None) is not None else 0
        after = 1 if getattr(local, "hook", None) is not None else 0
        return "%d:%d" % (inside, after)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
