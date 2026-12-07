"""twin for hermes_cli/models.py:_configured_custom_provider_ids."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_configured_custom_provider_ids"
    C_FN = "_configured_custom_provider_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.load_config = lambda: fx.get("config") or {"providers": {"p1": {"name": "My Prov"}}}
        prov_stub = types.ModuleType("hermes_cli.providers")
        prov_stub.custom_provider_slug = lambda name, key: "slug-" + str(key)
        saved_cfg = sys.modules.get("hermes_cli.config")
        saved_prov = sys.modules.get("hermes_cli.providers")
        try:
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.providers"] = prov_stub
            r = self._fn()
            return ",".join(sorted(r))
        finally:
            if saved_cfg is None:
                sys.modules.pop("hermes_cli.config", None)
            else:
                sys.modules["hermes_cli.config"] = saved_cfg
            if saved_prov is None:
                sys.modules.pop("hermes_cli.providers", None)
            else:
                sys.modules["hermes_cli.providers"] = saved_prov

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
