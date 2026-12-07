"""twin for hermes_cli/gateway.py:_is_official_docker_checkout."""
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
    PY_FN = "_is_official_docker_checkout"
    C_FN = "_is_official_docker_checkout"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = tempfile.mkdtemp()
        root = Path(td)
        if fx.get("entrypoint"):
            (root / "docker").mkdir(parents=True, exist_ok=True)
            (root / "docker" / "entrypoint.sh").write_text("x")
        saved_root = getattr(mod, "PROJECT_ROOT", None)
        try:
            if saved_root is not None:
                mod.PROJECT_ROOT = root
            r = self._fn()
            entry = (root / "docker" / "entrypoint.sh").is_file()
            return "%s|%s" % ("1" if r else "0", "1" if entry else "0")
        finally:
            if saved_root is not None:
                mod.PROJECT_ROOT = saved_root

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
