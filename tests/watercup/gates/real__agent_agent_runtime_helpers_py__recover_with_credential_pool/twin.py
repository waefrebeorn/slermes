"""twin for agent/agent_runtime_helpers.py:recover_with_credential_pool."""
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
    PY_FN = "recover_with_credential_pool"
    C_FN = "recover_with_credential_pool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_credential_pool=None)
        r = self._fn(agent, status_code=fx.get("status_code") or 429, has_retried_429=False)
        return "|".join(str(x) for x in r) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
