"""twin for hermes_cli/auth.py:_select_nous_invoke_jwt."""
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
    PY_FN = "_select_nous_invoke_jwt"
    C_FN = "_select_nous_invoke_jwt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_nous as _an
        state = {}
        _an._select_nous_invoke_jwt(state, access_token=fx.get("access_token") or "AT1")
        return str(state.get("access_token"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
