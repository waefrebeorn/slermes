"""twin for hermes_cli/gateway_windows.py:_resolve_detached_python."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_resolve_detached_python"
    C_FN = "_resolve_detached_python"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        scripts = td / "venv" / "Scripts"
        scripts.mkdir(parents=True)
        (scripts / "pythonw.exe").write_text("")
        (scripts / "python.exe").write_text("")
        exe, venv_dir, extra = self._fn(str(scripts / "pythonw.exe"))
        return "%s|%s|%d" % (Path(exe).name, Path(venv_dir).name, len(extra))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
