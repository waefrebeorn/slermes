"""twin for agent/auxiliary_client.py:_nous_portal_account_has_fresh_paid_access."""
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
    PY_FN = "_nous_portal_account_has_fresh_paid_access"
    C_FN = "_nous_portal_account_has_fresh_paid_access"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.nous_account")
        stub.get_nous_portal_account_info = lambda force_fresh=False: types.SimpleNamespace(paid_service_access=bool(fx.get("paid")))
        saved_na = sys.modules.get("hermes_cli.nous_account")
        try:
            sys.modules["hermes_cli.nous_account"] = stub
            return str(self._fn())
        finally:
            if saved_na is None:
                sys.modules.pop("hermes_cli.nous_account", None)
            else:
                sys.modules["hermes_cli.nous_account"] = saved_na

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
