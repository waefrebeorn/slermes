"""twin for agent/auxiliary_client.py:_normalize_aux_provider."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_normalize_aux_provider"
    C_FN = "*auxc_normalize_aux_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_read_main_provider", None)
        try:
            if saved is not None:
                mod._read_main_provider = lambda: fx.get("main") or ""
            return self._fn(fx.get("p"))
        finally:
            if saved is not None:
                mod._read_main_provider = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
