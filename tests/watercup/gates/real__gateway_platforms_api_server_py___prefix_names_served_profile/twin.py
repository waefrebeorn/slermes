"""twin for gateway/platforms/api_server.py:_prefix_names_served_profile."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_prefix_names_served_profile"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.profiles as _prof
        saved = _prof.profile_matches_home
        try:
            def _match(profile, home=None):
                if fx.get("raises"):
                    raise RuntimeError("boom")
                return bool(fx.get("matches"))
            _prof.profile_matches_home = _match
            return "1" if self._fn(fx.get("profile") or "") else "0"
        finally:
            _prof.profile_matches_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
