"""twin for agent/auxiliary_client.py:_auth_refresh_provider_for_route."""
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
    PY_FN = "_auth_refresh_provider_for_route"
    C_FN = "aux__auth_refresh_provider_for_route"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_alias = getattr(mod, "_provider_alias_table", None)
        try:
            if saved_alias is not None:
                mod._provider_alias_table = lambda: dict(getattr(mod, "_LOCAL_SERVER_ALIASES", {}) or {})
            return self._fn(fx.get("resolved") or "", fx.get("base") or "")
        finally:
            if saved_alias is not None:
                mod._provider_alias_table = saved_alias

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
