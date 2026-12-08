"""twin for agent/model_metadata.py:fetch_model_metadata."""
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
    PY_FN = "fetch_model_metadata"
    C_FN = "fetch_model_metadata"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_c = getattr(mod, "_model_metadata_cache", None)
        saved_t = getattr(mod, "_model_metadata_cache_time", None)
        try:
            mod._model_metadata_cache = {"a": {"context_length": 5}}
            mod._model_metadata_cache_time = time.time()
            r = self._fn()
            return "count:%d" % len(r) if isinstance(r, dict) else str(r)
        finally:
            mod._model_metadata_cache = saved_c
            mod._model_metadata_cache_time = saved_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
