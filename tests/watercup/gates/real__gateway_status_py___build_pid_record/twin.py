"""twin for gateway/status.py:_build_pid_record."""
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
    PY_FN = "_build_pid_record"
    C_FN = "_build_pid_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        stub = types.ModuleType("process_identity")
        stub.pid_namespace_id = lambda: "ns1"
        saved_stub = sys.modules.get("process_identity")
        saved_getpid = _os.getpid
        saved_argv = mod._record_argv
        saved_start = mod._get_process_start_time
        saved_home = mod._get_process_hermes_home
        try:
            sys.modules["process_identity"] = stub
            _os.getpid = lambda: int(fx.get("pid") or 0)
            mod._record_argv = lambda: list(fx.get("argv") or [])
            mod._get_process_start_time = lambda pid: fx.get("start_time")
            mod._get_process_hermes_home = lambda: Path(fx.get("home") or "/h")
            r = self._fn()
            home = str(r.get("hermes_home") or "").replace("\\", "/")
            import re as _re
            home = _re.sub(r"^[A-Za-z]:", "", home)
            return "%s|%s|%s|%s|%s|%s" % (r.get("pid"), r.get("kind"), ",".join(r.get("argv") or []), r.get("start_time"), home, r.get("pidns"))
        finally:
            if saved_stub is None:
                sys.modules.pop("process_identity", None)
            else:
                sys.modules["process_identity"] = saved_stub
            _os.getpid = saved_getpid
            mod._record_argv = saved_argv
            mod._get_process_start_time = saved_start
            mod._get_process_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
