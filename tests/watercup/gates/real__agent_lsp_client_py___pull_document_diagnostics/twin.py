"""twin for agent/lsp/client.py:_pull_document_diagnostics."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_pull_document_diagnostics"
    C_FN = "_pull_document_diagnostics"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_pull_document_diagnostics" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        exc_cls = vars(self._mod).get("LSPProtocolError") or type("LSPProtocolError", (Exception,), {})
        obj = object.__new__(owner_cls)
        obj._docs = {}
        async def _boom(method, params, timeout=None):
            raise exc_cls("nope")
        obj._send_request_with_retry = _boom
        try:
            r = asyncio.run(obj._pull_document_diagnostics(str(Path(tempfile.mkdtemp()) / "x.py")))
            return "returned" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
