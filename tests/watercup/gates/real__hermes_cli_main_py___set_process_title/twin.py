"""twin for hermes_cli/main.py:_set_process_title."""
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
    PY_FN = "_set_process_title"
    C_FN = "_set_process_title"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        stub = types.ModuleType("setproctitle")
        calls = []
        if fx.get("setproctitle_ok"):
            stub.setproctitle = lambda title: calls.append(title)
        else:
            def _raise(title):
                raise ImportError("nope")
            stub.setproctitle = _raise
        plat_stub = types.ModuleType("platform")
        plat_stub.system = lambda: "Windows"
        saved_s = sys.modules.get("setproctitle")
        saved_p = sys.modules.get("platform")
        saved_ct = sys.modules.get("ctypes")
        try:
            if fx.get("setproctitle_ok"):
                sys.modules["setproctitle"] = stub
            else:
                sys.modules.pop("setproctitle", None)
            sys.modules["platform"] = plat_stub
            ct_stub = types.ModuleType("ctypes")
            sys.modules["ctypes"] = ct_stub
            self._fn()
            return "setproctitle:%s" % calls[0] if calls else "noop"
        finally:
            for _k, _v in (("setproctitle", saved_s), ("platform", saved_p), ("ctypes", saved_ct)):
                if _v is None:
                    sys.modules.pop(_k, None)
                else:
                    sys.modules[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
