"""twin for hermes_cli/auth.py:get_api_key_provider_status."""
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
    PY_FN = "get_api_key_provider_status"
    C_FN = "get_api_key_provider_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_env = os.environ.get("OPENAI_API_KEY")
        try:
            if fx.get("set_env"):
                os.environ["OPENAI_API_KEY"] = "sk-test-1"
            else:
                os.environ.pop("OPENAI_API_KEY", None)
            r = self._fn(fx.get("provider_id") or "openai")
            if isinstance(r, dict):
                return "%s|%s" % (r.get("configured"), r.get("source"))
            return str(r)
        finally:
            if saved_env is None:
                os.environ.pop("OPENAI_API_KEY", None)
            else:
                os.environ["OPENAI_API_KEY"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
