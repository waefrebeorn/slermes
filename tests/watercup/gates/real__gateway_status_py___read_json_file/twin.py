"""twin for gateway/status.py:_read_json_file."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_read_json_file"
    C_FN = "_read_json_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile
        td = Path(tempfile.mkdtemp())
        p = td / "state.json"
        if fx.get("file_exists"):
            if fx.get("valid_obj"):
                p.write_text(json.dumps({"pid": fx.get("obj_pid")}))
            elif fx.get("bare_pid"):
                p.write_text(str(fx.get("bare_value")))
            else:
                p.write_text("not json")
        r = self._fn(p, bare_pid_ok=bool(fx.get("bare_ok")))
        if not isinstance(r, dict):
            return "none"
        return "pid=%s" % r.get("pid")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
