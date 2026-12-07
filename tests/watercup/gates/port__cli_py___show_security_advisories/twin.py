"""twin for cli.py:_show_security_advisories."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_show_security_advisories"
    C_FN = "_show_security_advisories"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_show_security_advisories" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.security_advisories")
        stub.detect_compromised = lambda: []
        stub.startup_banner = lambda compromised: ""
        saved_sa = sys.modules.get("hermes_cli.security_advisories")
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.security_advisories"] = stub
            r = obj._show_security_advisories()
            return "returned" if r is None else "value"
        finally:
            if saved_sa is None:
                sys.modules.pop("hermes_cli.security_advisories", None)
            else:
                sys.modules["hermes_cli.security_advisories"] = saved_sa

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
