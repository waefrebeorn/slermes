"""twin for hermes_cli/config.py:resolve_ephemeral_system_prompt_from_config."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config.py"
    PY_FN = "resolve_ephemeral_system_prompt_from_config"
    C_FN = "resolve_ephemeral_system_prompt_from_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(fx.get("snapshot") or {})
            return "None" if r is None else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
