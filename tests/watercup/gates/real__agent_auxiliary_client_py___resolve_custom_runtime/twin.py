"""twin for agent/auxiliary_client.py:_resolve_custom_runtime."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_resolve_custom_runtime"
    C_FN = "auxc_resolve_custom_runtime_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.runtime_provider as _rp
        import hermes_cli.auth as _auth
        saved_rp = _rp.resolve_runtime_provider
        saved_scoped = mod._scoped_key_env
        def _fake_rp(**kw):
            if fx.get("auth_error"):
                raise _auth.AuthError("nope")
            if fx.get("runtime") is None:
                raise RuntimeError("generic boom")
            return fx["runtime"]
        def _scoped(name):
            return (fx.get("scoped_base") or "") if name == "OPENAI_BASE_URL" else (fx.get("scoped_key") or "")
        try:
            _rp.resolve_runtime_provider = _fake_rp
            mod._scoped_key_env = _scoped
            r = self._fn()
            if r[0] is None:
                return "none"
            return "|".join(str(x or "") for x in r)
        finally:
            _rp.resolve_runtime_provider = saved_rp
            mod._scoped_key_env = saved_scoped

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
