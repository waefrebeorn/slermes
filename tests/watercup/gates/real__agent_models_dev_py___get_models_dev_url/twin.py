"""twin for agent/models_dev.py:_get_models_dev_url."""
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
    PY_FN = "_get_models_dev_url"
    C_FN = "_get_models_dev_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cfg = getattr(mod, "_cfg_get", None)
        try:
            if saved_cfg is not None:
                mod._cfg_get = lambda *a, **kw: fx.get("url") or ""
            return str(self._fn())[:30]
        finally:
            if saved_cfg is not None:
                mod._cfg_get = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
