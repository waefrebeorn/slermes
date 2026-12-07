"""twin for agent/credential_pool.py:custom_provider_pool_key_candidates."""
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
    PY_FN = "custom_provider_pool_key_candidates"
    C_FN = "custom_provider_pool_key_candidates"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("agent.custom_entry_pool")
        stub.custom_entry_for_endpoint = lambda base_url, provider_name=None, config=None: (fx.get("match_norm") or "", fx.get("match_entry") or {})
        saved_ce = sys.modules.get("agent.custom_entry_pool")
        try:
            sys.modules["agent.custom_entry_pool"] = stub
            r = self._fn(fx.get("base_url") or "https://x.example", fx.get("provider_name"))
            return ",".join(str(x) for x in r)
        finally:
            if saved_ce is None:
                sys.modules.pop("agent.custom_entry_pool", None)
            else:
                sys.modules["agent.custom_entry_pool"] = saved_ce

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
