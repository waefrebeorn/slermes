"""twin for agent/auxiliary_client.py:_aux_openrouter_settings."""
import json
import sys
import tempfile
import time as _time_mod
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase
import hermes_cli.config as _cfg


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_aux_openrouter_settings"
    C_FN = "auxc_aux_openrouter_settings"

    def call(self, inp, inputs, idx=0):
        fixture_cfg = json.loads(inp)
        mod = self._mod
        saved = _cfg.load_config_readonly
        try:
            _cfg.load_config_readonly = lambda: fixture_cfg
            r = self._fn()
            return ("1" if r[0] else "0") + ":" + r[1]
        finally:
            _cfg.load_config_readonly = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
