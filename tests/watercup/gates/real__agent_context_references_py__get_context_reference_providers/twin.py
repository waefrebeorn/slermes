"""twin for agent/context_references.py:get_context_reference_providers."""
import asyncio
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
    PY_MODULE = "agent/context_references.py"
    PY_FN = "get_context_reference_providers"
    C_FN = "get_context_reference_providers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_context_reference_providers", None)
        try:
            if saved is not None:
                mod._context_reference_providers = {}
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            if saved is not None:
                mod._context_reference_providers = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
