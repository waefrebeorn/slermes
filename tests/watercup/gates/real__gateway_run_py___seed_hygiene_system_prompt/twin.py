"""twin for gateway/run.py:_seed_hygiene_system_prompt."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_seed_hygiene_system_prompt"
    C_FN = "gw_seed_hygiene_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        r = self._fn(agent, fx.get("row"))
        return "%d|%s" % (1 if r else 0, agent._cached_system_prompt)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
