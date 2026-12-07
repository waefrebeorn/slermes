"""twin for agent/models_dev.py:get_provider_info."""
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
    PY_FN = "get_provider_info"
    C_FN = "get_provider_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_mid = getattr(mod, "_models_dev_id", None)
        saved_rp = getattr(mod, "_registry_provider", None)
        try:
            if saved_mid is not None:
                mod._models_dev_id = lambda provider, config=None: None
            if saved_rp is not None:
                mod._registry_provider = lambda mdev_id, allow_network=True: None
            r = self._fn(fx.get("provider_id") or "nope")
            return "None" if r is None else type(r).__name__
        finally:
            if saved_mid is not None:
                mod._models_dev_id = saved_mid
            if saved_rp is not None:
                mod._registry_provider = saved_rp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
