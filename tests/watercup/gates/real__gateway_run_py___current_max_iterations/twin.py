"""twin for gateway/run.py:_current_max_iterations."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_current_max_iterations"
    C_FN = "gw_resolve_turn_limit_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_reload = mod._reload_runtime_env_preserving_config_authority
        saved_ov = mod.get_hermes_home_override
        saved_bridge = mod._load_bridge_config
        saved_env = os.environ.get("HERMES_MAX_ITERATIONS")
        try:
            mod._reload_runtime_env_preserving_config_authority = lambda: None
            _saved_exists = mod.config_exists
            mod.config_exists = lambda path: True
            if fx.get("override"):
                mod.get_hermes_home_override = lambda: "/ov"
                mod._load_bridge_config = lambda path: {"agent": {"max_turns": fx.get("max_turns")}} if fx.get("max_turns") is not None else {}
            else:
                mod.get_hermes_home_override = lambda: None
                if fx.get("env_val") is None:
                    os.environ.pop("HERMES_MAX_ITERATIONS", None)
                else:
                    os.environ["HERMES_MAX_ITERATIONS"] = str(fx.get("env_val"))
            return "%d" % self._fn()
        finally:
            mod._reload_runtime_env_preserving_config_authority = saved_reload
            mod.config_exists = _saved_exists
            mod.get_hermes_home_override = saved_ov
            mod._load_bridge_config = saved_bridge
            if saved_env is None:
                os.environ.pop("HERMES_MAX_ITERATIONS", None)
            else:
                os.environ["HERMES_MAX_ITERATIONS"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
