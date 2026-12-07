"""twin for gateway/session.py:neutralize_untrusted_inline_text."""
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
    PY_MODULE = "gateway/session.py"
    PY_FN = "neutralize_untrusted_inline_text"
    C_FN = "neutralize_untrusted_inline_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("value") or "a\nb"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
