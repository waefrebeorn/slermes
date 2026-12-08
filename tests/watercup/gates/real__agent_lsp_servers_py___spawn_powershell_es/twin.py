"""twin for agent/lsp/servers.py:_spawn_powershell_es."""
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
    PY_FN = "_spawn_powershell_es"
    C_FN = "_spawn_powershell_es"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-pses2-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        os.environ.pop("PSES_BUNDLE_PATH", None)
        ctx_cls = vars(self._mod).get("ServerContext")
        ctx = ctx_cls(workspace_root="C:/ws", install_strategy="off") if ctx_cls else types.SimpleNamespace(workspace_root="C:/ws", install_strategy="off", binary_overrides={}, env_overrides={}, init_overrides={}, trusted=False)
        r = self._fn("C:/ws", ctx)
        return "None" if r is None else str(Path(r.command[0]).name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
