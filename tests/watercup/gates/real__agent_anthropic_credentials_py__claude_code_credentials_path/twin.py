"""twin for agent/anthropic_credentials.py:claude_code_credentials_path."""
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
    PY_FN = "claude_code_credentials_path"
    C_FN = "claude_code_credentials_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _prev = os.environ.get("CLAUDE_CONFIG_DIR")
        os.environ["CLAUDE_CONFIG_DIR"] = "/cfgdir"
        try:
            r = self._fn()
            return Path(str(r)).name
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if _prev is None:
                os.environ.pop("CLAUDE_CONFIG_DIR", None)
            else:
                os.environ["CLAUDE_CONFIG_DIR"] = _prev

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
