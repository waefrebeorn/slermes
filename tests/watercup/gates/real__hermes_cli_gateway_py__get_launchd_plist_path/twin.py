"""twin for hermes_cli/gateway.py:get_launchd_plist_path."""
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
    PY_FN = "get_launchd_plist_path"
    C_FN = "get_launchd_plist_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        pwd_stub = types.ModuleType("pwd")
        pwd_stub.getpwuid = lambda uid: types.SimpleNamespace(pw_dir="/Users/alice")
        saved_pwd = sys.modules.get("pwd")
        import os as _os
        saved_getuid = getattr(_os, "getuid", None)
        saved_suffix = mod._profile_suffix
        try:
            sys.modules["pwd"] = pwd_stub
            mod._profile_suffix = lambda: fx.get("suffix")
            _os.getuid = lambda: 501
            r = self._fn()
            return str(r).replace("\\", "/")
        finally:
            if saved_pwd is None:
                sys.modules.pop("pwd", None)
            else:
                sys.modules["pwd"] = saved_pwd
            if saved_getuid is None:
                try:
                    del _os.getuid
                except AttributeError:
                    pass
            else:
                _os.getuid = saved_getuid
            mod._profile_suffix = saved_suffix

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
