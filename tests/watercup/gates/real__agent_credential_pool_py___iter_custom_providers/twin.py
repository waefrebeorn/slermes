"""twin for agent/credential_pool.py:_iter_custom_providers."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "_iter_custom_providers"
    C_FN = "_iter_custom_providers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        stub.get_compatible_custom_providers = lambda cfg=None: fx.get("providers") or []
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_load = self._mod._load_config_safe
        try:
            sys.modules["hermes_cli.config"] = stub
            self._mod._load_config_safe = lambda: {}
            r = list(self._fn())
            return ",".join(str(n) for n, _e in r)
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            self._mod._load_config_safe = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
