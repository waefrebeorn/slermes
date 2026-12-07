"""twin for hermes_cli/cli_commands_mixin.py:_compose_in_editor."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cli_commands_mixin.py"
    PY_FN = "_compose_in_editor"
    C_FN = "_compose_in_editor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_compose_in_editor" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        calls = []
        class _Done:
            returncode = 0
        saved_run = getattr(mod.subprocess, "call", None) if hasattr(mod, "subprocess") else None
        saved_env = {k: os.environ.get(k) for k in ("VISUAL", "EDITOR")}
        obj = object.__new__(owner_cls)
        try:
            os.environ.pop("VISUAL", None)
            os.environ["EDITOR"] = "fake-editor --flag"
            if saved_run is not None:
                def _fake_run(argv, **kw):
                    calls.append(list(argv))
                    return 0
                mod.subprocess.call = _fake_run
            r = obj._compose_in_editor(fx.get("initial_text") or "hello draft")
            return "kept" if "hello draft" in r else "lost:%r" % r[:40]
        finally:
            if saved_run is not None:
                mod.subprocess.call = saved_run
            for _k, _v in saved_env.items():
                if _v is None:
                    os.environ.pop(_k, None)
                else:
                    os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
