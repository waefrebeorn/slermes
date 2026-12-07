"""twin for gateway/platforms/base.py:is_network_accessible."""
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
    PY_FN = "is_network_accessible"
    C_FN = "gw_net_accessible_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import socket as _sock
        saved = _sock.getaddrinfo
        kind = int(fx.get("kind") or 0)
        try:
            if kind == 3:
                _sock.getaddrinfo = lambda *a, **kw: [( _sock.AF_INET, _sock.SOCK_STREAM, 6, "", ("127.0.0.1", 0))]
            elif kind == 4:
                _sock.getaddrinfo = lambda *a, **kw: [(_sock.AF_INET, _sock.SOCK_STREAM, 6, "", ("93.184.216.34", 0))]
            elif kind == 5:
                def _boom(*a, **kw):
                    raise _sock.gaierror("nope")
                _sock.getaddrinfo = _boom
            hosts = {0: "127.0.0.1", 1: "::ffff:127.0.0.1", 2: "93.184.216.34", 3: "example.local", 4: "example.com", 5: "missing.invalid"}
            r = self._fn(hosts.get(kind, ""))
            return "1" if r else "0"
        finally:
            _sock.getaddrinfo = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
