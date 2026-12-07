"""twin for agent/agent_runtime_helpers.py:configured_cache_ttl."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "configured_cache_ttl"
    C_FN = "configured_cache_ttl"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config")
        stub.load_config_readonly = lambda: fx.get("config") or {"prompt_caching": {"cache_ttl": "1h"}}
        saved_cfg = sys.modules.get("hermes_cli.config")
        try:
            sys.modules["hermes_cli.config"] = stub
            return str(self._fn())
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
