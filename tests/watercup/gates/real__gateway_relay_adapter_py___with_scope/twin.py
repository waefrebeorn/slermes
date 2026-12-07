"""twin for gateway/relay/adapter.py:_with_scope."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/adapter.py"
    PY_FN = "_with_scope"
    C_FN = "_with_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.RelayAdapter):
            pass
        R = object.__new__(_Sub)
        caches = fx.get("caches") or {}
        R._scope_by_chat = {"c1": caches.get("scope_id")} if caches.get("scope_id") else {}
        R._dm_user_by_chat = {"c1": caches.get("user_id")} if caches.get("user_id") else {}
        R._profile_by_chat = {"c1": caches.get("profile")} if caches.get("profile") else {}
        r = R._with_scope("c1", fx.get("metadata"))
        parts = []
        for k in ("scope_id", "user_id", "profile"):
            if r.get(k):
                parts.append("%s=%s" % (k, r[k]))
        return ";".join(parts) if parts else "none"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
