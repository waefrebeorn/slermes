"""twin for agent/auxiliary_client.py:_read_main_base_url."""
import json
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase
import hermes_cli.config as _cfg


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_read_main_base_url"
    C_FN = "auxc_read_main_field_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_rt = mod._RUNTIME_MAIN_CONTEXT.get()
        saved_ro = _cfg.load_config_readonly
        saved_full = _cfg.load_config
        try:
            mod._RUNTIME_MAIN_CONTEXT.set(fx.get("runtime"))
            _cfg.load_config_readonly = lambda: fx.get("cfg") or {}
            _cfg.load_config = lambda: fx.get("cfg") or {}
            return self._fn()
        finally:
            mod._RUNTIME_MAIN_CONTEXT.set(saved_rt)
            _cfg.load_config_readonly = saved_ro
            _cfg.load_config = saved_full

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
