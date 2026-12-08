"""twin for gateway/config.py:_env_multiplex_profiles_override."""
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
    PY_MODULE = "gateway/config.py"
    PY_FN = "_env_multiplex_profiles_override"
    C_FN = "_env_multiplex_profiles_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("GATEWAY_MULTIPLEX_PROFILES", None)
        try:
            r = self._fn()
            return "None" if r is None else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
