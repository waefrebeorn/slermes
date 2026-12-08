"""twin for hermes_cli/nous_account.py:_select_nous_pool_entry."""
import base64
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
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_select_nous_pool_entry"
    C_FN = "_select_nous_pool_entry"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import importlib
        cp = importlib.import_module("agent.credential_pool")
        e1 = types.SimpleNamespace(agent_key_expires_at="2026-01-01T00:00:00Z", expires_at=None, priority=1, label="first")
        e2 = types.SimpleNamespace(agent_key_expires_at="2027-01-01T00:00:00Z", expires_at=None, priority=1, label="second")
        class _Pool:
            def has_credentials(self):
                return True
            def entries(self):
                return [e1, e2]
        cp.load_pool = lambda _prov: _Pool()
        r = self._fn()
        return "None" if r is None else str(getattr(r, "label", ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
