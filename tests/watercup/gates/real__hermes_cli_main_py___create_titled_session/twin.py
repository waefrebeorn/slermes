"""twin for hermes_cli/main.py:_create_titled_session."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_create_titled_session"
    C_FN = "_create_titled_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.gateway_session_store")
        def _create(title):
            if fx.get("raise"):
                raise RuntimeError("db locked")
            return fx.get("session_id")
        stub.create_titled_session = _create
        saved = sys.modules.get("hermes_cli.gateway_session_store")
        try:
            sys.modules["hermes_cli.gateway_session_store"] = stub
            r = self._fn(fx.get("title") or "My Title")
            return r if r else "none"
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli.gateway_session_store", None)
            else:
                sys.modules["hermes_cli.gateway_session_store"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
