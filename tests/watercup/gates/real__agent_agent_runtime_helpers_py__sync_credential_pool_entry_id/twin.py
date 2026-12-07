"""twin for agent/agent_runtime_helpers.py:sync_credential_pool_entry_id."""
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
    PY_FN = "sync_credential_pool_entry_id"
    C_FN = "sync_credential_pool_entry_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_credential_pool=None, api_key="k")
        self._fn(agent)
        return str(agent._credential_pool_entry_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
