"""twin for gateway/run.py:_multiplex_profile_homes."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_multiplex_profile_homes"
    C_FN = "gw_multiplex_homes_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import hermes_cli.profiles as _hp
        saved = _hp.profiles_to_serve
        reserved = fx.get("reserved") if fx.get("has_reserved") else None
        config = types.SimpleNamespace(_runtime_profile_homes=reserved)
        try:
            _hp.profiles_to_serve = lambda multiplex=False: [(Path(a), Path(b)) for a, b in (fx.get("served") or [])]
            r = self._fn(config)
            return ",".join(("%s=%s" % (str(a), str(b))).replace("\\", "/") for a, b in r)
        finally:
            _hp.profiles_to_serve = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
