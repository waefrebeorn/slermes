"""twin for agent/auxiliary_client.py:_extract_url_query_params."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_extract_url_query_params"
    C_FN = "*auxc_extract_url_query_params_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        clean, params = self._fn(fx.get("u") or "")
        if params is None:
            return clean + "|none"
        return clean + "|" + ",".join(k + "=" + v for k, v in params.items())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
