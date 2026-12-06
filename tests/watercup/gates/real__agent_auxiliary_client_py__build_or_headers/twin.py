"""twin for agent/auxiliary_client.py:build_or_headers."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "build_or_headers"
    C_FN = "*auxc_build_or_headers_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("HERMES_OPENROUTER_CACHE", "HERMES_OPENROUTER_CACHE_TTL")}
        try:
            for k in saved:
                _os.environ.pop(k, None)
            if fx.get("env_cache"):
                _os.environ["HERMES_OPENROUTER_CACHE"] = fx["env_cache"]
            if fx.get("env_ttl"):
                _os.environ["HERMES_OPENROUTER_CACHE_TTL"] = fx["env_ttl"]
            return json.dumps(self._fn(fx.get("or_config")))
        finally:
            for k, v in saved.items():
                if v is None:
                    _os.environ.pop(k, None)
                else:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
