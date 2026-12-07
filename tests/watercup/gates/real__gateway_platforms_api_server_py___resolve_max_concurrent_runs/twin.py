"""twin for gateway/platforms/api_server.py:_resolve_api_server_int."""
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
    PY_FN = "_resolve_api_server_int"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.config as _cfg
        saved = (_cfg.cfg_get, _cfg.load_config)
        try:
            def _cfg_get(cfg, *path, default=None):
                if fx.get("raises"):
                    raise RuntimeError("cfg boom")
                return fx.get("value")
            _cfg.cfg_get = _cfg_get
            _cfg.load_config = lambda: {}
            return str(mod.APIServerAdapter._resolve_api_server_int(fx.get("key") or "k", default=int(fx.get("default_v") or 0)))
        finally:
            (_cfg.cfg_get, _cfg.load_config) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
