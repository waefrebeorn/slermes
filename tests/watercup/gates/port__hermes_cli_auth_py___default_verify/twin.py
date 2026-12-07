"""twin for hermes_cli/auth.py:_default_verify."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_default_verify"
    C_FN = "_default_verify"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_device_flow as _dfmod
        r = _dfmod._default_verify()
        return type(r).__name__ if not isinstance(r, bool) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
