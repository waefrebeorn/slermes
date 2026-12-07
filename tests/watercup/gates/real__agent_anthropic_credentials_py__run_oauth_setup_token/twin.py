"""twin for agent/anthropic_credentials.py:run_oauth_setup_token."""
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
    PY_FN = "run_oauth_setup_token"
    C_FN = "run_oauth_setup_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        ad_mod = None
        try:
            import agent.anthropic_adapter as _ad
            ad_mod = _ad
            saved = getattr(_ad, "find_claude_code_cli", None)
            if saved is not None:
                _ad.find_claude_code_cli = lambda name: None
        except Exception:
            pass
        try:
            r = self._fn()
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if ad_mod is not None and saved is not None:
                ad_mod.find_claude_code_cli = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
