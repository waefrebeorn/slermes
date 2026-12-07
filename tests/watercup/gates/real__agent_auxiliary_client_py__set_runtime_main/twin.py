"""twin for agent/auxiliary_client.py:set_runtime_main."""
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
    PY_FN = "set_runtime_main"
    C_FN = "aux__set_runtime_main_ctx"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._normalize_main_runtime(None)
        token = self._fn(fx.get("provider") or "", fx.get("model") or "", base_url=fx.get("base_url") or "", api_key=fx.get("api_key") or "", api_mode=fx.get("api_mode") or "", auth_mode=fx.get("auth_mode") or "")
        try:
            return mod._runtime_main_value("provider") + "|" + mod._runtime_main_value("model")
        finally:
            mod.reset_runtime_main(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
