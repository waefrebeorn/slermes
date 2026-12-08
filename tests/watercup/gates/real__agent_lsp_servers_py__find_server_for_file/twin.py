"""twin for agent/lsp/servers.py:find_server_for_file."""
import importlib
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
    PY_MODULE = "agent/lsp/servers.py"
    PY_FN = "find_server_for_file"
    C_FN = "find_server_for_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("path") or "x.py")
        return "None" if r is None else str(getattr(r, "server_id", ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
