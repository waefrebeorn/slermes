"""twin for agent/agent_runtime_helpers.py:_session_id_for_heal_log."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_session_id_for_heal_log"
    C_FN = "_session_id_for_heal_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_logging")
        stub._session_context = types.SimpleNamespace(session_id=fx.get("session_id") or "sess9")
        saved_hl = sys.modules.get("hermes_logging")
        try:
            sys.modules["hermes_logging"] = stub
            return str(self._fn())
        finally:
            if saved_hl is None:
                sys.modules.pop("hermes_logging", None)
            else:
                sys.modules["hermes_logging"] = saved_hl

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
