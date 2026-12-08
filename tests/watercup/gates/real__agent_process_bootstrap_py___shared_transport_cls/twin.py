"""twin for agent/process_bootstrap.py:_shared_transport_cls."""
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
    PY_MODULE = "agent/process_bootstrap.py"
    PY_FN = "_shared_transport_cls"
    C_FN = "_shared_transport_cls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_SharedTransport", None)
        class _Sentinel:
            pass
        try:
            mod._SharedTransport = _Sentinel
            r = self._fn()
            return "value:%s" % type(r).__name__
        finally:
            mod._SharedTransport = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
