"""twin for agent/auxiliary_client.py:_compression_threshold_for_model."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_compression_threshold_for_model"
    C_FN = "auxc_compression_threshold_for_model_p"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("m"), fx.get("p"), allow_codex_gpt55_autoraise=bool(fx.get("allow")))
        return "none" if r is None else "%g" % r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
