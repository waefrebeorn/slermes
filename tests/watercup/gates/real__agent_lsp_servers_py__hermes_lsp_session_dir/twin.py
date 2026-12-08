"""twin for agent/lsp/servers.py:hermes_lsp_session_dir."""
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
    PY_FN = "hermes_lsp_session_dir"
    C_FN = "hermes_lsp_session_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-pses-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        r = self._fn()
        return "/".join(Path(r).parts[-2:])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
