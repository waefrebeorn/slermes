"""twin for gateway/run.py:_float_env."""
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
    PY_FN = "_float_env"
    C_FN = "gw_float_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = os.environ.pop("WC_FLOAT_ENV_X", None)
        try:
            if fx.get("set"):
                os.environ["WC_FLOAT_ENV_X"] = fx.get("raw") or ""
            return "%g" % self._fn("WC_FLOAT_ENV_X", fx.get("default") or 0.0)
        finally:
            if saved is None:
                os.environ.pop("WC_FLOAT_ENV_X", None)
            else:
                os.environ["WC_FLOAT_ENV_X"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
