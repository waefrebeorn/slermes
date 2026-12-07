"""twin for gateway/run.py:_is_user_authorized_for_source."""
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
    PY_FN = "_is_user_authorized_for_source"
    C_FN = "gw_authz_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        seen = {}
        def _auth(source, **kw):
            seen.update(kw)
            return bool(fx.get("authorized"))
        R._is_user_authorized = _auth
        R._under_authorization_profile = lambda source, check: check()
        r = R._is_user_authorized_for_source(object(), allow_adapter_delegation=not bool(fx.get("delegation_off")))
        mode = "off" if seen.get("allow_adapter_delegation") is False else "default"
        return "%d|%s" % (1 if r else 0, mode)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
