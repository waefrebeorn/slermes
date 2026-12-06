"""twin for agent/auxiliary_client.py:_transient_retry_count."""
import json
import os
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_transient_retry_count"
    C_FN = "auxc_transient_retry_count_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.config as _cfg
        saved = _cfg.load_config
        try:
            _cfg.load_config = lambda: fx
            return str(self._fn())
        finally:
            _cfg.load_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
