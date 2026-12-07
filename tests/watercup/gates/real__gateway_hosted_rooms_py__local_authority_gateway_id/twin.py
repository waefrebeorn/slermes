"""twin for gateway/hosted_rooms.py:local_authority_gateway_id."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from functools import partial
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "local_authority_gateway_id"
    C_FN = "local_authority_gateway_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.install_identity")
        stub.get_install_id = lambda: ""
        saved = sys.modules.get("hermes_cli.install_identity")
        try:
            sys.modules["hermes_cli.install_identity"] = stub
            try:
                r = self._fn()
                return "value:%s" % r
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is None:
                sys.modules.pop("hermes_cli.install_identity", None)
            else:
                sys.modules["hermes_cli.install_identity"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
