"""twin for gateway/run.py:_stamp_hygiene_compression_provenance."""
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
    PY_FN = "_stamp_hygiene_compression_provenance"
    C_FN = "*gw_stamp_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Agent:
            def _touch_activity(self, desc, provenance=None):
                if fx.get("raises"):
                    raise RuntimeError("boom")
        try:
            self._fn(_Agent(), "desc", "prov", "label")
            return "touched"
        except Exception:
            return "swallowed"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
