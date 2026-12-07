"""twin for agent/auxiliary_client.py:_normalize_vision_provider."""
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
    PY_FN = "_normalize_vision_provider"
    C_FN = "*auxc_normalize_vision_provider_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_provider_alias_table", None)
        try:
            if saved is not None:
                _local = dict(getattr(mod, "_LOCAL_SERVER_ALIASES", {}) or {})
                _local.update(fx.get("aliases") or {})
                mod._provider_alias_table = lambda: dict(_local)
            saved_main = getattr(mod, "_read_main_provider", None)
            if saved_main is not None:
                mod._read_main_provider = lambda: fx.get("main") or ""
            return self._fn(fx.get("p"))
        finally:
            if saved is not None:
                mod._provider_alias_table = saved
            if saved_main is not None:
                mod._read_main_provider = saved_main

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
