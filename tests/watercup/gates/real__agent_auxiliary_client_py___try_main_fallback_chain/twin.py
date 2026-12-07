"""twin for agent/auxiliary_client.py:_try_main_fallback_chain."""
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
    PY_FN = "_try_main_fallback_chain"
    C_FN = "_try_main_fallback_chain"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config_readonly = lambda: {}
        fb_stub = types.ModuleType("hermes_cli.fallback_config")
        fb_stub.get_fallback_chain = lambda cfg: []
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_fb = sys.modules.get("hermes_cli.fallback_config")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.fallback_config"] = fb_stub
            client, model, label = self._fn("compression", "openai")
            return "%s|%s|%s" % (client, model, label)
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_fb is None:
                sys.modules.pop("hermes_cli.fallback_config", None)
            else:
                sys.modules["hermes_cli.fallback_config"] = saved_fb

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
