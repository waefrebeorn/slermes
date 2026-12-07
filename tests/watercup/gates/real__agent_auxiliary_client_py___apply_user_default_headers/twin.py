"""twin for agent/auxiliary_client.py:_apply_user_default_headers."""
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
    PY_FN = "_apply_user_default_headers"
    C_FN = "*auxc_apply_user_default_headers_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.config as _cfg
        saved = _cfg.load_config
        try:
            _cfg.load_config = lambda: fx.get("cfg") or {}
            r = self._fn(fx.get("headers"))
            return "none" if r is None else json.dumps(r)
        finally:
            _cfg.load_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
