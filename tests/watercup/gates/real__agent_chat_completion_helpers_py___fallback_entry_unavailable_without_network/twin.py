"""twin for agent/chat_completion_helpers.py:_fallback_entry_unavailable_without_network."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/chat_completion_helpers.py"
    PY_FN = "_fallback_entry_unavailable_without_network"
    C_FN = "_fallback_entry_unavailable_without_network"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.auth")
        stub.get_provider_auth_state = lambda pid: {}
        saved_auth = sys.modules.get("hermes_cli.auth")
        agent = types.SimpleNamespace()
        try:
            sys.modules["hermes_cli.auth"] = stub
            return str(self._fn(agent, fx.get("fb") or {"provider": "nous"}))
        finally:
            if saved_auth is None:
                sys.modules.pop("hermes_cli.auth", None)
            else:
                sys.modules["hermes_cli.auth"] = saved_auth

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
