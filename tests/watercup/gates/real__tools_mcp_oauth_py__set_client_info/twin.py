"""twin for tools/mcp/oauth.py:set_client_info."""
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
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "set_client_info"
    C_FN = "set_client_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "set_client_info" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        mod = self._mod
        saved_json = getattr(mod, "_model_json", None)
        obj = object.__new__(owner_cls)
        obj._hermes_home = Path(tempfile.mkdtemp())
        obj._server_name = "srv"
        obj._client_info_path = lambda: Path(tempfile.mkdtemp()) / "client.json"
        obj._coerce_secret_auth_method = lambda data: None
        try:
            if saved_json is not None:
                mod._model_json = lambda m: {}
            r = asyncio.run(obj.set_client_info(types.SimpleNamespace()))
            return "returned" if r is None else "value"
        finally:
            if saved_json is not None:
                mod._model_json = saved_json

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
