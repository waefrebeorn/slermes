"""twin for gateway/platforms/api_server.py:_runtime_options_from_model_options."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_runtime_options_from_model_options"
    C_FN = "gw_apis_clean_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.APIServerAdapter)
        r = R._runtime_options_from_model_options(fx.get("model_options"))
        rc = r.get("reasoning_config") or {}
        en = rc.get("enabled")
        en_s = "True" if en is True else ("False" if en is False else "none")
        return "%s|%s|%s" % (en_s, rc.get("effort") or "none", r.get("service_tier") or "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
