"""twin for agent/auxiliary_client.py:_openai_http_client_kwargs."""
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
    PY_FN = "_openai_http_client_kwargs"
    C_FN = "*auxc_openai_http_client_kwargs_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import agent.process_bootstrap as _pb
        saved = _pb.build_keepalive_http_client
        mod = self._mod
        saved_verify = mod._resolve_aux_verify
        try:
            _pb.build_keepalive_http_client = (lambda *a, **kw: object()) if fx.get("builder_ok") else (lambda *a, **kw: (_ for _ in ()).throw(ImportError("nope")))
            mod._resolve_aux_verify = lambda url: True
            r = self._fn(fx.get("u") or "")
            return "client" if r.get("http_client") is not None else "empty"
        finally:
            _pb.build_keepalive_http_client = saved
            mod._resolve_aux_verify = saved_verify

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
