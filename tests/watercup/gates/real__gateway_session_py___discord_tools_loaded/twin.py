"""twin for gateway/session.py:_discord_tools_loaded."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "_discord_tools_loaded"
    C_FN = "_discord_tools_loaded"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_scopes = {}
        try:
            import agent.secret_scope as _scope
            saved_scopes["agent.secret_scope"] = _scope.get_secret
            _scope.get_secret = lambda name, default="": ""
            return str(self._fn())
        finally:
            if "agent.secret_scope" in saved_scopes:
                _scope.get_secret = saved_scopes["agent.secret_scope"]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
