"""twin for agent/auxiliary_client.py:_resolve_strict_vision_backend."""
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
    PY_FN = "_resolve_strict_vision_backend"
    C_FN = "auxc_resolve_strict_vision_backend_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reg = dict(mod._STRICT_VISION_BACKENDS)
        def _client_tag(model=None):
            return ("C", fx.get("backend_model"))
        try:
            mod._STRICT_VISION_BACKENDS.clear()
            if fx.get("present"):
                mod._STRICT_VISION_BACKENDS[_n := (fx.get("p") or "")] = _client_tag
            r = self._fn(fx.get("p") or "", fx.get("m"))
            if r[0] is None:
                return "none|"
            return "C|" + str(r[1] or "")
        finally:
            mod._STRICT_VISION_BACKENDS.clear()
            mod._STRICT_VISION_BACKENDS.update(saved_reg)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
