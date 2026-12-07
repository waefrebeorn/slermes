"""twin for hermes_cli/main.py:cmd_security."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "cmd_security"
    C_FN = "cmd_security"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.security_audit")
        stub.cmd_security_audit = lambda args: fx.get("audit_code")
        saved_s = sys.modules.get("hermes_cli.security_audit")
        try:
            sys.modules["hermes_cli.security_audit"] = stub
            args = types.SimpleNamespace(security_command=fx.get("security_command"))
            try:
                self._fn(args)
                return "returned"
            except SystemExit as e:
                base = "exit:%s" % e.code
                if fx.get("security_command") not in (None, "audit"):
                    base += "|unknown security subcommand: %s" % fx.get("security_command")
                return base
        finally:
            if saved_s is None:
                sys.modules.pop("hermes_cli.security_audit", None)
            else:
                sys.modules["hermes_cli.security_audit"] = saved_s

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
