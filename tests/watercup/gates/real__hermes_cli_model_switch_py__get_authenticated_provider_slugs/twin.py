"""twin for hermes_cli/model_switch.py:get_authenticated_provider_slugs."""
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
    PY_MODULE = "hermes_cli/model_switch.py"
    PY_FN = "get_authenticated_provider_slugs"
    C_FN = "get_authenticated_provider_slugs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "list_authenticated_providers", None)
        try:
            if saved is not None:
                mod.list_authenticated_providers = lambda **kw: [{"slug": "p1"}]
            r = self._fn()
            return ",".join(r) if isinstance(r, list) else str(r)
        finally:
            if saved is not None:
                mod.list_authenticated_providers = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
