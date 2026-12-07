"""twin for hermes_cli/auth.py:_save_model_choice."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_save_model_choice"
    C_FN = "_save_model_choice"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.auth_model_picker as _amp
        cfg_stub = types.ModuleType("hermes_cli.config")
        saved = []
        cfg_stub.load_config = lambda: {"model": "old"}
        cfg_stub.save_config = lambda c: saved.append(c)
        obs_stub = types.ModuleType("hermes_cli.observability.shared_metrics_setup")
        obs_stub.note_provider_setup_saved = lambda: None
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_obs = sys.modules.get("hermes_cli.observability.shared_metrics_setup")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.observability.shared_metrics_setup"] = obs_stub
            _amp._save_model_choice(fx.get("model_id") or "m1")
            return str((saved[0].get("model") or {}).get("default")) if saved else "none"
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_obs is None:
                sys.modules.pop("hermes_cli.observability.shared_metrics_setup", None)
            else:
                sys.modules["hermes_cli.observability.shared_metrics_setup"] = saved_obs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
