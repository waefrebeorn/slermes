"""twin for hermes_cli/nous_account.py:_error_info."""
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
    PY_FN = "_error_info"
    C_FN = "_error_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        failure = self._mod.BillingLookupFailure.RETRYABLE
        r = self._fn(error="boom", logged_in=False, failure=failure)
        return "%s:%s:%s:%s" % (r.source, r.failure, r.error, r.logged_in)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
