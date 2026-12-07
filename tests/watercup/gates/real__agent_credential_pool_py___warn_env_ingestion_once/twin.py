"""twin for agent/credential_pool.py:_warn_env_ingestion_once."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_warn_env_ingestion_once"
    C_FN = "_warn_env_ingestion_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = set(mod._ENV_INGESTION_WARNED)
        try:
            mod._ENV_INGESTION_WARNED.clear()
            self._fn(fx.get("provider") or "openrouter", fx.get("env_var") or "OPENROUTER_API_KEY")
            self._fn(fx.get("provider") or "openrouter", fx.get("env_var") or "OPENROUTER_API_KEY")
            return "%d" % len(mod._ENV_INGESTION_WARNED)
        finally:
            mod._ENV_INGESTION_WARNED.clear()
            mod._ENV_INGESTION_WARNED.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
