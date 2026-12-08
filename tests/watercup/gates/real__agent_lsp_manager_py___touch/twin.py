"""twin for agent/lsp/manager.py:_touch."""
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
    PY_MODULE = "agent/lsp/manager.py"
    PY_FN = "_touch"
    C_FN = "_touch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPService")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._state_lock = threading.Lock()
        client = types.SimpleNamespace(server_id="pyright")
        obj._clients = {("pyright", "C:/ws"): client}
        obj._last_used = {}
        obj._touch(client)
        return str(list(obj._last_used.keys()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
