"""twin for tools/process_registry.py:_pty_reader_loop."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_pty_reader_loop"
    C_FN = "_pty_reader_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        session = types.SimpleNamespace(exited=True, proc=None, _lock=__import__("threading").RLock())
        try:
            r = obj._pty_reader_loop(session)
            return "returned" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
