"""twin for agent/auxiliary_client.py:get_available_vision_backends."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "get_available_vision_backends"
    C_FN = "auxc_get_available_vision_backends_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_main = mod._read_main_provider
        saved_model = mod._read_main_model
        saved_strict = mod._resolve_strict_vision_backend
        saved_resolve = mod.resolve_provider_client
        strict_map = fx.get("strict") or {}
        try:
            mod._read_main_provider = lambda: fx.get("main") or ""
            mod._read_main_model = lambda: "main-model"
            mod._resolve_strict_vision_backend = lambda p, m=None: (object(), m) if (strict_map.get(p) or (p == fx.get("main") and fx.get("main_strict"))) else (None, None)
            mod.resolve_provider_client = lambda *a, **kw: (object(), "main-model") if fx.get("main_resolve") else (None, None)
            return json.dumps(self._fn())
        finally:
            mod._read_main_provider = saved_main
            mod._read_main_model = saved_model
            mod._resolve_strict_vision_backend = saved_strict
            mod.resolve_provider_client = saved_resolve

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
