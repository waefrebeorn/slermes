"""twin for agent/auxiliary_client.py:auxiliary_max_tokens_param."""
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
    PY_FN = "auxiliary_max_tokens_param"
    C_FN = "*auxc_max_tokens_param_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import agent.provider_route_hooks as _hooks
        saved_base = mod._current_custom_base_url
        saved_scoped = mod._scoped_key_env
        saved_nous = mod._read_nous_auth
        saved_route = _hooks.route_answer
        saved_forces = _hooks.model_forces_max_completion_tokens
        try:
            mod._current_custom_base_url = lambda: fx.get("custom_base") or ""
            mod._scoped_key_env = lambda name: "k" if fx.get("scoped") else ""
            mod._read_nous_auth = lambda: ({"x": 1} if fx.get("nous_auth") else None)
            _hooks.route_answer = lambda *a, **kw: "max_completion_tokens" if fx.get("route_mct") else ""
            _hooks.model_forces_max_completion_tokens = lambda m: bool(fx.get("forces"))
            return json.dumps(self._fn(fx.get("value") or 0, model=fx.get("model")))
        finally:
            mod._current_custom_base_url = saved_base
            mod._scoped_key_env = saved_scoped
            mod._read_nous_auth = saved_nous
            _hooks.route_answer = saved_route
            _hooks.model_forces_max_completion_tokens = saved_forces

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
