"""twin for hermes_cli/kanban.py:_check_dispatcher_presence."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban.py"
    PY_FN = "_check_dispatcher_presence"
    C_FN = "_check_dispatcher_presence"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("gateway.status")
        def _boom(*a, **kw):
            raise RuntimeError("probe-fail")
        stub.resolve_gateway_liveness = _boom
        saved_gs = sys.modules.get("gateway.status")
        try:
            sys.modules["gateway.status"] = stub
            r = self._fn(fx.get("hermes_home"))
            return "%s|%s" % (r[0], r[1])
        finally:
            if saved_gs is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_gs

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
