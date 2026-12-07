"""twin for gateway/platforms/api_server.py:_resolve_model_name."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_resolve_model_name"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.model_switch as _ms
        import hermes_cli.profiles as _prof
        saved = (_ms.resolve_effective_model, _prof.get_active_profile_name)
        try:
            _ms.resolve_effective_model = lambda explicit, profile_name, fallback: fx.get("result")
            def _active():
                if fx.get("profile_raises"):
                    raise RuntimeError("boom")
                return fx.get("profile")
            _prof.get_active_profile_name = _active
            return mod.APIServerAdapter._resolve_model_name(fx.get("explicit") or "")
        finally:
            (_ms.resolve_effective_model, _prof.get_active_profile_name) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
