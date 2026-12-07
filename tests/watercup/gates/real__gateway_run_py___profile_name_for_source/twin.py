"""twin for gateway/run.py:_profile_name_for_source."""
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
    PY_FN = "_profile_name_for_source"
    C_FN = "gw_profile_name_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from gateway.config import Platform as _Platform
        R = object.__new__(mod.GatewayRunner)
        R.config = types.SimpleNamespace(multiplex_profiles=bool(fx.get("multiplex")), profile_routes=[object()] if fx.get("routes") else None, _runtime_profile_homes=[(n, Path("/h/" + n)) for n in (fx.get("served") or [])])
        def _match(routes, **kw):
            if fx.get("matcher_raises"):
                raise RuntimeError("boom")
            if not fx.get("matched"):
                return None
            return types.SimpleNamespace(name=fx.get("mname") or "", profile=fx.get("mprofile") or "")
        import gateway.profile_routing as _pr
        saved_match = _pr.match_profile_route
        source = types.SimpleNamespace(platform=_Platform.DISCORD, chat_id="123", guild_id=None, thread_id=None, parent_chat_id=None, user_id=None)
        try:
            _pr.match_profile_route = _match
            try:
                r = R._profile_name_for_source(source)
                return "none" if r is None else r
            except Exception as exc:
                return "reject:" + str(exc.args[0])
        finally:
            _pr.match_profile_route = saved_match

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
