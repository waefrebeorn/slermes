"""twin for gateway/run.py:_handoff_watch_scopes."""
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
    PY_FN = "_handoff_watch_scopes"
    C_FN = "*gw_handoff_scopes_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        config = types.SimpleNamespace(multiplex_profiles=bool(fx.get("multiplex")), _runtime_profile_homes=[(n, Path(h)) for n, h in (fx.get("homes") or [])])
        runner = types.SimpleNamespace(config=config)
        if fx.get("resolver_raises"):
            saved = mod._multiplex_profile_homes
            try:
                mod._multiplex_profile_homes = lambda c: (_ for _ in ()).throw(RuntimeError("boom"))
                r = self._fn(runner)
            finally:
                mod._multiplex_profile_homes = saved
        else:
            r = self._fn(runner)
        return ",".join("%s=%s" % (str(n), str(h).replace("\\", "/")) for n, h in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
