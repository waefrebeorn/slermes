"""twin for agent/auxiliary_client.py:_task_prefers_fast_model."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_task_prefers_fast_model"
    C_FN = "aux_task_prefers_fast_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._get_auxiliary_task_config
        try:
            mod._get_auxiliary_task_config = lambda task, _seen=frozenset(): (fx.get("cfg") or {})
            return "1" if self._fn(fx.get("t")) else "0"
        finally:
            mod._get_auxiliary_task_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
