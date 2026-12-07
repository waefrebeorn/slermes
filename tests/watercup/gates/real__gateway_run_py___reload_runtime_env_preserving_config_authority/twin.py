"""twin for gateway/run.py:_reload_runtime_env_preserving_config_authority."""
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
    PY_FN = "_reload_runtime_env_preserving_config_authority"
    C_FN = "*gw_reload_env_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.secret_scope as _ss
        calls = []
        saved = (_ss.is_multiplex_active, mod.load_hermes_dotenv, mod._bridge_max_turns_from_config, mod._hermes_home)
        try:
            _ss.is_multiplex_active = lambda: bool(fx.get("multiplex"))
            mod.load_hermes_dotenv = lambda **kw: calls.append("load")
            mod._bridge_max_turns_from_config = lambda home: calls.append("bridge")
            mod._hermes_home = Path("/tmp/home")
            self._fn()
            return "+".join(calls) if calls else "none"
        finally:
            (_ss.is_multiplex_active, mod.load_hermes_dotenv, mod._bridge_max_turns_from_config, mod._hermes_home) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
