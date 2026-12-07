"""twin for hermes_cli/model_switch.py:_ensure_direct_aliases."""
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
    PY_FN = "_ensure_direct_aliases"
    C_FN = "_ensure_direct_aliases"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_a = getattr(mod, "DIRECT_ALIASES", None)
        saved_l = getattr(mod, "_DIRECT_ALIAS_LOADED", None)
        saved_i = getattr(mod, "_direct_alias_source_identity", None)
        try:
            if saved_a is not None:
                mod.DIRECT_ALIASES = {"x": 1}
            if saved_l is not None:
                mod._DIRECT_ALIAS_LOADED = {}
            if saved_i is not None:
                mod._direct_alias_source_identity = lambda: None
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_a is not None:
                mod.DIRECT_ALIASES = saved_a
            if saved_l is not None:
                mod._DIRECT_ALIAS_LOADED = saved_l
            if saved_i is not None:
                mod._direct_alias_source_identity = saved_i

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
