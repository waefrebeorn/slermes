"""twin for hermes_cli/gateway.py:_system_service_identity."""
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
    PY_FN = "_system_service_identity"
    C_FN = "_system_service_identity"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        pwd_stub = types.ModuleType("pwd")
        pwd_stub.getpwnam = lambda u: types.SimpleNamespace(pw_gid=1000, pw_dir="/home/" + u, pw_uid=1000)
        grp_stub = types.ModuleType("grp")
        grp_stub.getgrgid = lambda gid: types.SimpleNamespace(gr_name="grp")
        saved_pwd = sys.modules.get("pwd")
        saved_grp = sys.modules.get("grp")
        saved_env = {k: _os.environ.get(k) for k in ("SUDO_USER", "USER", "LOGNAME")}
        try:
            sys.modules["pwd"] = pwd_stub
            sys.modules["grp"] = grp_stub
            for k in saved_env:
                _os.environ.pop(k, None)
            if fx.get("sudo_user") is not None:
                _os.environ["SUDO_USER"] = fx.get("sudo_user")
            try:
                r = self._fn(fx.get("run_as_user"))
                return "|".join(str(x) for x in r)
            except ValueError as e:
                msg = str(e)
                return "raise:root" if "root" in msg else "raise:empty"
        finally:
            for k in ("pwd", "grp"):
                saved_mod = saved_pwd if k == "pwd" else saved_grp
                if saved_mod is None:
                    sys.modules.pop(k, None)
                else:
                    sys.modules[k] = saved_mod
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
