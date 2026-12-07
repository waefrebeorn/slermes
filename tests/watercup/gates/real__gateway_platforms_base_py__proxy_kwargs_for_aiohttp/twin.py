"""twin for gateway/platforms/base.py:proxy_kwargs_for_aiohttp."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "proxy_kwargs_for_aiohttp"
    C_FN = "*gw_proxy_kwargs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._aiohttp_socks_connector
        try:
            mod._aiohttp_socks_connector = lambda url: object() if fx.get("connector") else None
            sk, rk = self._fn(fx.get("url"))
            if "connector" in sk:
                return "connector"
            if not sk and not rk:
                return "ignored" if fx.get("has_url") else "empty"
            return "proxy"
        finally:
            mod._aiohttp_socks_connector = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
