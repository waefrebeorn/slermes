"""twin for agent/auxiliary_client.py:aux_progress_hook."""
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
    PY_FN = "aux_progress_hook"
    C_FN = "aux__aux_progress_hook"

    def call(self, inp, inputs, idx=0):
        mod = self._mod
        calls = []
        def _hook(*a, **kw):
            calls.append(1)
        saved = getattr(mod._aux_progress, "hook", None)
        try:
            mod._aux_progress.hook = None
            before = 1 if mod._aux_progress_active() else 0
            with self._fn(_hook):
                inside = 1 if mod._aux_progress_active() else 0
                mod._notify_aux_progress()
            after = 1 if mod._aux_progress_active() else 0
            return "%d:%d:%d:%d" % (before, inside, len(calls), after)
        finally:
            mod._aux_progress.hook = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
