"""twin for gateway/run.py:_gateway_compression_progress_notices_enabled."""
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
    PY_FN = "_gateway_compression_progress_notices_enabled"
    C_FN = "gw_compression_notices_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._load_gateway_config
        def _load():
            if fx.get("raises"):
                raise RuntimeError("boom")
            return fx.get("cfg")
        try:
            mod._load_gateway_config = _load
            return "1" if self._fn() else "0"
        finally:
            mod._load_gateway_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
