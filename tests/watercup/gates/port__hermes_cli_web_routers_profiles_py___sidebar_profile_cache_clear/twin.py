"""twin for hermes_cli/web_routers/profiles.py:_sidebar_profile_cache_clear."""
import json
import os
import sys
import tempfile
import threading
import types
from collections import OrderedDict
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/profiles.py"
    PY_FN = "_sidebar_profile_cache_clear"
    C_FN = "_sidebar_profile_cache_clear"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_SIDEBAR_PROFILE_CACHE", None)
        try:
            if saved is not None:
                mod._SIDEBAR_PROFILE_CACHE = OrderedDict({("k", 1): {"a": 1}})
            r = self._fn()
            return "count:%d" % len(mod._SIDEBAR_PROFILE_CACHE) if saved is not None else "nocache"
        finally:
            if saved is not None:
                mod._SIDEBAR_PROFILE_CACHE = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
