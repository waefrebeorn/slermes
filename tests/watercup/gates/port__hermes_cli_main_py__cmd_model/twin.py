"""twin for hermes_cli/main.py:cmd_model."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "cmd_model"
    C_FN = "mn_cmd_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.models as _models_mod
        import hermes_cli.observability.shared_metrics_setup as _obs_mod
        calls = []
        saved_clear = _models_mod.clear_provider_models_cache
        saved_surf = _obs_mod.provider_setup_surface
        saved_tty = mod._require_tty
        class _Surface:
            def __enter__(self):
                return self
            def __exit__(self, *a):
                return False
            def __call__(self, *a, **kw):
                calls.append("surface")
        try:
            _models_mod.clear_provider_models_cache = lambda: calls.append("cleared")
            _obs_mod.provider_setup_surface = lambda *a, **kw: _Surface()
            mod._require_tty = lambda name: calls.append("tty")
            args = types.SimpleNamespace(refresh=bool(fx.get("refresh")))
            self._fn(args)
            return "tty|%s" % ("cleared" if "cleared" in calls else "plain")
        finally:
            _models_mod.clear_provider_models_cache = saved_clear
            _obs_mod.provider_setup_surface = saved_surf
            mod._require_tty = saved_tty

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
