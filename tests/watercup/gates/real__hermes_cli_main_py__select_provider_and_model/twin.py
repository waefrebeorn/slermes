"""twin for hermes_cli/main.py:select_provider_and_model."""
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
    PY_FN = "select_provider_and_model"
    C_FN = "select_provider_and_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config = lambda: dict(fx.get("config") or {})
        models_stub = types.ModuleType("hermes_cli.models")
        models_stub._PROVIDER_LABELS = dict(fx.get("provider_labels") or {})
        saved_c = sys.modules.get("hermes_cli.config")
        saved_m = sys.modules.get("hermes_cli.models")
        saved_map = getattr(mod, "_named_custom_provider_map", None)
        saved_resolve = getattr(mod, "_resolve_active_provider", None)
        saved_pick = getattr(mod, "_pick_provider", None)
        import io as _io, contextlib as _cl, os as _os
        saved_env = _os.environ.get("HERMES_INFERENCE_PROVIDER")
        _buf = _io.StringIO()
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.models"] = models_stub
            if saved_map is not None:
                mod._named_custom_provider_map = lambda config: {}
            if saved_resolve is not None:
                mod._resolve_active_provider = lambda config, model_cfg, effective, cmap: fx.get("active")
            if saved_pick is not None:
                mod._pick_provider = lambda config, active, labels, cmap: None
            _os.environ.pop("HERMES_INFERENCE_PROVIDER", None)
            with _cl.redirect_stdout(_buf):
                self._fn(types.SimpleNamespace(tag="a"))
            return "|".join(_buf.getvalue().splitlines())
        finally:
            if saved_c is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_c
            if saved_m is None:
                sys.modules.pop("hermes_cli.models", None)
            else:
                sys.modules["hermes_cli.models"] = saved_m
            if saved_map is not None:
                mod._named_custom_provider_map = saved_map
            if saved_resolve is not None:
                mod._resolve_active_provider = saved_resolve
            if saved_pick is not None:
                mod._pick_provider = saved_pick
            if saved_env is None:
                _os.environ.pop("HERMES_INFERENCE_PROVIDER", None)
            else:
                _os.environ["HERMES_INFERENCE_PROVIDER"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
