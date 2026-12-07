"""twin for agent/auxiliary_client.py:_resolve_provider_vision_default."""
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
    PY_FN = "_resolve_provider_vision_default"
    C_FN = "*auxc_resolve_provider_vision_default_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import providers as _providers
        saved = _providers.get_provider_profile
        class _Prof:
            def default_vision_model(self):
                return fx.get("profile")
        try:
            _providers.get_provider_profile = lambda pid: _Prof()
            r = self._fn(fx.get("p") or "")
            return "none" if r is None else r
        finally:
            _providers.get_provider_profile = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
