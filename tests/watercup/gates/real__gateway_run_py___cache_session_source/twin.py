"""twin for gateway/run.py:_cache_session_source."""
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
    PY_FN = "_cache_session_source"
    C_FN = "gw_cache_source_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import dataclasses
        @dataclasses.dataclass
        class _Src:
            tag: str = "x"
        mod = self._mod
        R = object.__new__(mod.GatewayRunner)
        from collections import OrderedDict
        od = OrderedDict()
        for e in fx.get("entries") or []:
            od[e.get("key")] = _Src(e.get("key"))
        R._session_sources = od
        R._session_sources_max = int(fx.get("max") or 512)
        R._cache_session_source(fx.get("key") or "", _Src(fx.get("key")))
        return ",".join(R._session_sources.keys())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
