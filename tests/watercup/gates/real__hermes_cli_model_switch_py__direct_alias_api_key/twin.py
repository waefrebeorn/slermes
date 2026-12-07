"""twin for hermes_cli/model_switch.py:direct_alias_api_key."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "direct_alias_api_key"
    C_FN = "direct_alias_api_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        alias = types.SimpleNamespace(api_key=fx.get("api_key") or "lit", key_env="")
        try:
            r = self._fn(alias)
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
