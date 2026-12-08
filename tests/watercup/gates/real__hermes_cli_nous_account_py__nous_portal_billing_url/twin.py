"""twin for hermes_cli/nous_account.py:nous_portal_billing_url."""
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
    PY_FN = "nous_portal_billing_url"
    C_FN = "nous_portal_billing_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(None))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
