"""twin for agent/model_metadata.py:_note_if_connect_timeout.

Exceptions are passed as their qualified CLASS NAME, which is all the C side can see; the twin
builds a real exception object of that class so the reference does an actual isinstance().
"""
import json
import types

from watercup_twin_runtime import TwinBase


def _make_exc(name):
    if not name:
        return BaseException()
    mod, _, cls = name.rpartition(".")
    try:
        if mod == "httpx":
            import httpx
            return getattr(httpx, cls)("boom")
        if mod in ("requests", "requests.exceptions"):
            import requests
            return getattr(requests, cls)("boom")
        if mod:
            base = types.ModuleType(mod)
            klass = type(cls, (BaseException,), {})
            klass.__module__ = mod
            return klass("boom")
    except Exception:
        pass
    klass = type(cls or name, (BaseException,), {})
    return klass("boom")


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_note_if_connect_timeout"
    C_FN = "mm_note_if_connect_timeout"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        url = spec.get("url", "")
        self._mod._endpoint_blackhole_cache.clear()
        try:
            self._mod._note_if_connect_timeout(_make_exc(spec.get("exc", "")), url)
            r = self._mod._endpoint_blackholed(url)
            return f"{1 if r else 0};len={len(self._mod._endpoint_blackhole_cache)}"
        finally:
            self._mod._endpoint_blackhole_cache.clear()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
