"""twin for agent/auxiliary_client.py:_refresh_provider_credentials."""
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
    PY_FN = "_refresh_provider_credentials"
    C_FN = "_refresh_provider_credentials"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_norm = getattr(mod, "_normalize_aux_provider", None)
        saved_ref = dict(getattr(mod, "_CREDENTIAL_REFRESHERS", {}) or {})
        stub = types.ModuleType("providers")
        stub.get_provider_profile = lambda name: None
        saved_pkg = sys.modules.get("providers")
        try:
            if saved_norm is not None:
                mod._normalize_aux_provider = lambda p: p
            mod._CREDENTIAL_REFRESHERS.clear()
            sys.modules["providers"] = stub
            return str(self._fn(fx.get("provider") or "testprov"))
        finally:
            if saved_norm is not None:
                mod._normalize_aux_provider = saved_norm
            mod._CREDENTIAL_REFRESHERS.clear()
            mod._CREDENTIAL_REFRESHERS.update(saved_ref)
            if saved_pkg is None:
                sys.modules.pop("providers", None)
            else:
                sys.modules["providers"] = saved_pkg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
