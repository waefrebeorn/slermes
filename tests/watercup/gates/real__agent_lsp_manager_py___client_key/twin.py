"""twin for agent/lsp/manager.py:_client_key."""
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
    PY_FN = "_client_key"
    C_FN = "_client_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        srv = types.SimpleNamespace(server_id="pyright", multi_root=True)
        return str(self._fn(srv, fx.get("root") or "C:/ws", True))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
