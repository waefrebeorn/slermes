"""twin for agent/models_dev.py:_models_dev_to_hermes_ids."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_models_dev_to_hermes_ids"
    C_FN = "_models_dev_to_hermes_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_pids = getattr(mod, "_profile_models_dev_ids", None)
        try:
            if saved_pids is not None:
                mod._profile_models_dev_ids = lambda: fx.get("profile_ids") or {}
            return ",".join(str(x) for x in self._fn(fx.get("mdev_id") or "openai"))
        finally:
            if saved_pids is not None:
                mod._profile_models_dev_ids = saved_pids

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
