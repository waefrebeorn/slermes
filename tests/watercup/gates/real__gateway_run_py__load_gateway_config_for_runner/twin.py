"""twin for gateway/run.py:load_gateway_config_for_runner."""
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
    PY_FN = "load_gateway_config_for_runner"
    C_FN = "gw_load_runner_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.gateway_multiplex_mode as _gm
        import agent.secret_scope as _ss
        import hermes_constants as _hc
        import contextlib as _cl
        probe_cfg = types.SimpleNamespace(multiplex_profiles=bool(fx.get("probe_multiplex")), tag=fx.get("probe_tag") or "")
        scoped_cfg = types.SimpleNamespace(multiplex_profiles=False, tag=fx.get("scoped_tag") or "")
        loads = []
        def _load():
            loads.append(1)
            return scoped_cfg if len(loads) > 1 else probe_cfg
        saved = (mod.load_gateway_config, _gm.resolve_multiplex_mode, _gm.log_multiplex_decision, _ss.set_multiplex_active, _hc.get_default_hermes_root, mod._profile_runtime_scope)
        try:
            mod.load_gateway_config = _load
            _gm.resolve_multiplex_mode = lambda cfg: bool(fx.get("probe_multiplex"))
            _gm.log_multiplex_decision = lambda v: None
            _ss.set_multiplex_active = lambda v: None
            _hc.get_default_hermes_root = lambda: Path("/defhome")
            def _scope(home):
                if fx.get("scope_raises"):
                    raise RuntimeError("boom")
                return _cl.nullcontext()
            mod._profile_runtime_scope = _scope
            r = self._fn()
            kind = "scoped" if r is scoped_cfg else "probe"
            return kind + "|" + r.tag
        finally:
            (mod.load_gateway_config, _gm.resolve_multiplex_mode, _gm.log_multiplex_decision, _ss.set_multiplex_active, _hc.get_default_hermes_root, mod._profile_runtime_scope) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
