"""twin for cli.py:show_config."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "show_config"
    C_FN = "show_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "show_config" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        backend_stub = types.ModuleType("hermes_cli.config_backend")
        backend_stub.config_exists = lambda p: False
        backend_stub.get_config_backend = lambda: types.SimpleNamespace(supports_file_tooling=lambda: True, describe=lambda h: "x")
        cfg_stub = types.ModuleType("hermes_cli.config")
        cfg_stub.DEFAULT_CONFIG = {}
        cfg_stub.cfg_get = lambda defaults, *keys: None
        _saved = {n: sys.modules.get(n) for n in ("hermes_cli.config_backend", "hermes_cli.config", "hermes_cli.config_turn_limit")}
        ctl_stub = types.ModuleType("hermes_cli.config_turn_limit")
        ctl_stub.turn_limit_label = lambda *a, **kw: "lbl"
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.config_backend"] = backend_stub
            sys.modules["hermes_cli.config"] = cfg_stub
            sys.modules["hermes_cli.config_turn_limit"] = ctl_stub
            r = obj.show_config()
            return "returned" if r is None else str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            for _n, _v in _saved.items():
                if _v is None:
                    sys.modules.pop(_n, None)
                else:
                    sys.modules[_n] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
