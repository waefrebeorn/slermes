"""twin for hermes_cli/auth.py:is_rate_limited_auth_error."""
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
    PY_FN = "is_rate_limited_auth_error"
    C_FN = "is_rate_limited_auth_error"

    def call(self, inp, inputs, idx=0):
        # Fixture fields: kind ("auth"|"generic"), code, relogin_required.
        # Python checks isinstance(AuthError) and not relogin_required
        # and code in (CODEX_RATE_LIMITED_CODE, MODEL_RATE_LIMITED_CODE).
        fx = json.loads(inp)
        mod = self._mod
        if fx.get("kind") == "generic":
            return str(self._fn(RuntimeError("x")))
        err = mod.AuthError("x", code=fx.get("code"),
                            relogin_required=bool(fx.get("relogin_required")))
        return str(self._fn(err))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
