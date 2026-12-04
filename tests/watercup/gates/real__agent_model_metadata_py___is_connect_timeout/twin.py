"""twin for agent/model_metadata.py:_is_connect_timeout (class name as the argument).

The input names an exception CLASS; the twin builds the matching httpx object so the
Python side runs its real isinstance() test.
"""
from watercup_twin_runtime import TwinBase

import httpx


class _Dummy(Exception):
    pass


_CLASSES = {
    "ConnectTimeout": httpx.ConnectTimeout,
    "ReadTimeout": httpx.ReadTimeout,
    "WriteTimeout": httpx.WriteTimeout,
    "PoolTimeout": httpx.PoolTimeout,
    "ConnectError": httpx.ConnectError,
    "TimeoutException": httpx.TimeoutException,
    "HTTPError": httpx.HTTPError,
}


def _make(name):
    cls = _CLASSES.get(name.split(".")[-1])
    if cls is None:
        obj = _Dummy(name)
        obj.__class__.__name__ = name.split(".")[-1]
        return obj
    if name.startswith("httpx.") or "." not in name:
        return cls("boom")
    return _Dummy(name)


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_is_connect_timeout"
    C_FN = "mm_is_connect_timeout"

    def call(self, inp, inputs, idx=0):
        return "True" if self._mod._is_connect_timeout(_make(inp)) else "False"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
