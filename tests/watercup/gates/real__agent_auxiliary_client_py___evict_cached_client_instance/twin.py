"""twin for agent/auxiliary_client.py:_evict_cached_client_instance."""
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
    PY_FN = "_evict_cached_client_instance"
    C_FN = "*auxc_evict_instance_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = dict(mod._client_cache)
        class _Fake:
            def __init__(self, tag, real=None):
                self.tag = tag
                self._real_client = real
        try:
            mod._client_cache.clear()
            objs = {}
            for e in fx.get("entries") or []:
                real = _Fake(e["real"]) if e.get("real") else None
                if real is not None:
                    objs[e["real"]] = real
                mod._client_cache[e["key"]] = (_Fake(e["client"], real), None, None)
            target_tag = fx.get("target")
            target = objs.get(target_tag)
            if target is None:
                for e in fx.get("entries") or []:
                    if e.get("client") == target_tag:
                        pass
                target = object()
                for _k, _v in mod._client_cache.items():
                    if getattr(_v[0], "tag", None) == target_tag:
                        target = _v[0]
            r = self._fn(target if fx.get("target") else None)
            return "%d|%d" % (1 if r else 0, len(mod._client_cache))
        finally:
            mod._client_cache.clear()
            mod._client_cache.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
