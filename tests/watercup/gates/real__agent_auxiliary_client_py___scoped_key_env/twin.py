"""twin for agent/auxiliary_client.py:_scoped_key_env."""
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
    PY_FN = "_scoped_key_env"
    C_FN = "*auxc_scoped_key_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import agent.secret_scope as _ss
        saved = _ss.get_secret
        saved_env = {k: os.environ.get(k) for k in ("MY_KEY",)}
        def _fake(name):
            if fx.get("unscoped"):
                raise _ss.UnscopedSecretError("unscoped")
            return fx.get("scoped")
        try:
            _ss.get_secret = _fake
            if fx.get("env") is None:
                os.environ.pop("MY_KEY", None)
            else:
                os.environ["MY_KEY"] = fx["env"]
            return self._fn(fx.get("name") or "")
        finally:
            _ss.get_secret = saved
            for k, v in saved_env.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
