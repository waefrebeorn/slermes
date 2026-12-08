"""twin for agent/model_metadata.py:get_context_length_from_provider_error."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "get_context_length_from_provider_error"
    C_FN = "get_context_length_from_provider_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return "None" if self._fn(fx.get("error") or "no limit mentioned", fx.get("current") or 100000) is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
