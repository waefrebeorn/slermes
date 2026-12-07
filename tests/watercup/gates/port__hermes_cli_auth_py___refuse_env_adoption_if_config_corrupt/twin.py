"""twin for hermes_cli/auth.py:_refuse_env_adoption_if_config_corrupt."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_refuse_env_adoption_if_config_corrupt"
    C_FN = "_refuse_env_adoption_if_config_corrupt"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("hermes_cli.config_read_errors")
        stub.get_active_config_parse_failure = lambda: None
        saved_cre = sys.modules.get("hermes_cli.config_read_errors")
        try:
            sys.modules["hermes_cli.config_read_errors"] = stub
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_cre is None:
                sys.modules.pop("hermes_cli.config_read_errors", None)
            else:
                sys.modules["hermes_cli.config_read_errors"] = saved_cre

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
