"""twin for hermes_cli/auth.py:_external_process_auth_evidence."""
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
    PY_FN = "_external_process_auth_evidence"
    C_FN = "_external_process_auth_evidence"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cp = getattr(mod, "_credential_profile", None)
        try:
            if saved_cp is not None:
                mod._credential_profile = lambda pid: None
            r = self._fn(fx.get("provider_id") or "codex", fx.get("resolved_command") or "git")
            return "%s|%s" % (r[0], r[1])
        finally:
            if saved_cp is not None:
                mod._credential_profile = saved_cp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
