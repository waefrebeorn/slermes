"""twin for hermes_cli/gateway.py:_guard_official_docker_root_gateway."""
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
    PY_FN = "_guard_official_docker_root_gateway"
    C_FN = "_guard_official_docker_root_gateway"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_geteuid = getattr(_os, "geteuid", None)
        saved_official = mod._is_official_docker_checkout
        try:
            _os.geteuid = lambda: 0 if fx.get("euid0") else 1000
            mod._is_official_docker_checkout = lambda: bool(fx.get("official"))
            _os.environ["HERMES_ALLOW_ROOT_GATEWAY"] = "1" if fx.get("truthy") else ""
            try:
                self._fn()
                return "ok"
            except SystemExit as e:
                return "exit:%s" % e.code
        finally:
            if saved_geteuid is None:
                try:
                    del _os.geteuid
                except AttributeError:
                    pass
            else:
                _os.geteuid = saved_geteuid
            mod._is_official_docker_checkout = saved_official

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
