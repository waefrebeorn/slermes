"""twin for hermes_cli/local_runtime/supervisor.py:sweep_idle."""
import contextlib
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
    PY_MODULE = "hermes_cli/local_runtime/supervisor.py"
    PY_FN = "sweep_idle"
    C_FN = "sweep_idle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.port = 9
        obj.api_key = "k"
        obj.models = lambda timeout_s=30: {"m1": "loaded"}
        obj._probe_idle = lambda mid=None: True
        obj._idle_since = {"m1": 0.0}
        unloaded = []
        obj.unload_model = lambda mid: unloaded.append(mid)
        r = obj.sweep_idle(now=100000.0)
        return "%s:%s" % (r, unloaded)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
