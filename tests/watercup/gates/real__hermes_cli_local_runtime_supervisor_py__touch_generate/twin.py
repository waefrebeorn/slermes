"""twin for hermes_cli/local_runtime/supervisor.py:touch_generate."""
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
    PY_FN = "touch_generate"
    C_FN = "touch_generate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.port = 9
        obj.api_key = "k"
        def _req(route, body=None, timeout_s=30):
            return {"choices": [{"message": {"content": "paris"}}]}
        obj._request = _req
        return str(obj.touch_generate(fx.get("model") or "m1"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
