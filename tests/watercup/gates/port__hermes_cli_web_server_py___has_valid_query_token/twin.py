"""twin for hermes_cli/web_server.py:_has_valid_query_token."""
import asyncio
import contextlib
import importlib
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_has_valid_query_token"
    C_FN = "_has_valid_query_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(query_params={"token": "bad"}, headers={})
        try:
            return str(self._fn(req, fx.get("path") or "/api/files/download"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
