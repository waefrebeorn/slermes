"""twin for gateway/status.py:_get_code_identity_fields."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_get_code_identity_fields"
    C_FN = "_get_code_identity_fields"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.version_info")
        def _gi():
            if fx.get("raise"):
                raise RuntimeError("boom")
            return {"sha": fx.get("sha"), "version": fx.get("version")}
        stub.get_code_identity = _gi
        saved = sys.modules.get("hermes_cli.version_info")
        try:
            sys.modules["hermes_cli.version_info"] = stub
            r = self._fn()
            return "%s|%s" % (r.get("code_sha"), r.get("code_version")) if r else "None|None"
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli.version_info", None)
            else:
                sys.modules["hermes_cli.version_info"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
