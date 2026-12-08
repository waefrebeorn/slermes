"""twin for agent/lsp/servers.py:_find_pses_bundle."""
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
    PY_FN = "_find_pses_bundle"
    C_FN = "_find_pses_bundle"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        home = Path(tempfile.mkdtemp(prefix="ve-psesb-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_home = lambda: home
        os.environ.pop("PSES_BUNDLE_PATH", None)
        ctx_cls = vars(self._mod).get("ServerContext")
        ctx = ctx_cls(workspace_root="C:/ws") if ctx_cls else types.SimpleNamespace(binary_overrides={}, init_overrides={})
        return str(self._fn(ctx))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
