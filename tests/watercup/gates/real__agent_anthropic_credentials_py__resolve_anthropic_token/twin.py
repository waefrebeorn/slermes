"""twin for agent/anthropic_credentials.py:resolve_anthropic_token."""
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
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "resolve_anthropic_token"
    C_FN = "resolve_anthropic_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _prev = {}
        for _k in ("ANTHROPIC_TOKEN", "CLAUDE_CODE_OAUTH_TOKEN"):
            _prev[_k] = os.environ.pop(_k, None)
        try:
            r = self._fn()
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            for _k, _v in _prev.items():
                if _v is not None:
                    os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
