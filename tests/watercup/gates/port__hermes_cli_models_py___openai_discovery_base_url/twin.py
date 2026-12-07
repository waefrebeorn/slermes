"""twin for hermes_cli/models.py:_openai_discovery_base_url."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_openai_discovery_base_url"
    C_FN = "_openai_discovery_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_env = os.environ.get("OPENAI_BASE_URL")
        try:
            os.environ["OPENAI_BASE_URL"] = fx.get("env_url") or "https://env.example/"
            return str(self._fn(fx.get("provider") or "openai"))
        finally:
            if saved_env is None:
                os.environ.pop("OPENAI_BASE_URL", None)
            else:
                os.environ["OPENAI_BASE_URL"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
