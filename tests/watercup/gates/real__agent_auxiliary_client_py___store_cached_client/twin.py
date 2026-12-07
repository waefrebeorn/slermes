"""twin for agent/auxiliary_client.py:_store_cached_client."""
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
    PY_FN = "_store_cached_client"
    C_FN = "*auxc_cache_store_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        closed = []
        class _Fake:
            def __init__(self, tag):
                self.tag = tag
            def close(self):
                closed.append(self.tag)
        saved = dict(mod._client_cache)
        try:
            mod._client_cache.clear()
            clients = {}
            for e in fx.get("entries") or []:
                c = _Fake(e["client"])
                clients[e["client"]] = c
                mod._client_cache[e["key"]] = (c, None, None)
            out = []
            for op in fx.get("ops") or []:
                before_closed = len(closed)
                if op.get("probe_stub"):
                    self._fn(op.get("key"), mod._AuxProbeClientStub(), None)
                    out.append("skip")
                else:
                    c = clients.setdefault(op.get("client"), _Fake(op.get("client")))
                    self._fn(op.get("key"), c, None)
                    newly = closed[before_closed:]
                    out.append("%d|%s" % (len(mod._client_cache), ("closed:" + newly[0]) if newly else ""))
            return ",".join(out)
        finally:
            mod._client_cache.clear()
            mod._client_cache.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
