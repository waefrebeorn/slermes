"""twin for hermes_cli/gateway.py:_maybe_redirect_run_to_s6_supervision."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_maybe_redirect_run_to_s6_supervision"
    C_FN = "_maybe_redirect_run_to_s6_supervision"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_env = {k: _os.environ.get(k) for k in ("HERMES_GATEWAY_NO_SUPERVISE", "HERMES_S6_SUPERVISED_CHILD")}
        saved_disp = mod._dispatch_via_service_manager_if_s6
        try:
            _os.environ.pop("HERMES_GATEWAY_NO_SUPERVISE", None)
            _os.environ.pop("HERMES_S6_SUPERVISED_CHILD", None)
            if fx.get("env_no_supervise"):
                _os.environ["HERMES_GATEWAY_NO_SUPERVISE"] = "1"
            if fx.get("supervised_child"):
                _os.environ["HERMES_S6_SUPERVISED_CHILD"] = "1"
            mod._dispatch_via_service_manager_if_s6 = lambda action: bool(fx.get("dispatch_ok"))
            args = types.SimpleNamespace(no_supervise=bool(fx.get("no_supervise")))
            r = self._fn(args)
            return "1" if r else "0"
        finally:
            mod._dispatch_via_service_manager_if_s6 = saved_disp
            for k in saved_env:
                _os.environ.pop(k, None)
            for k, v in saved_env.items():
                if v is not None:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
