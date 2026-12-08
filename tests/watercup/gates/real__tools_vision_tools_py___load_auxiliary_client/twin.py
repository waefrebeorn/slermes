"""twin for tools/vision_tools.py:_load_auxiliary_client."""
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
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_load_auxiliary_client"
    C_FN = "_load_auxiliary_client"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.async_call_llm = None
        self._mod.extract_content_or_reasoning = None
        r = self._fn()
        return "%s:%s:%s" % (r, type(self._mod.async_call_llm).__name__, self._mod.async_call_llm is not None)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
