"""twin for hermes_cli/nous_account.py:_portal_base_url."""
import base64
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
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_portal_base_url"
    C_FN = "_portal_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        for _k in [k for k in os.environ if "NOUS" in k.upper()]:
            del os.environ[_k]
        return str(self._fn(fx.get("state") or {}))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
