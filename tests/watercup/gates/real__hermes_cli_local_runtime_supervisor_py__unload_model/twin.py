"""twin for hermes_cli/local_runtime/supervisor.py:unload_model."""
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
    PY_FN = "unload_model"
    C_FN = "unload_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.port = 9
        obj.api_key = "k"
        calls = []
        def _req(route, body=None, timeout_s=30):
            calls.append((route, body))
            return {}
        obj._request = _req
        obj.models = lambda timeout_s=30: {}
        obj.unload_model(fx.get("model") or "m1")
        return "%s:%s" % (calls[0][0], calls[0][1].get("model"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
