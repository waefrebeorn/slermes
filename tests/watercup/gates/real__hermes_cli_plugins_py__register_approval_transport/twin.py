"""twin for hermes_cli/plugins.py:register_approval_transport."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins.py"
    PY_FN = "register_approval_transport"
    C_FN = "register_approval_transport"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "register_approval_transport" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        stub = types.ModuleType("hermes_cli.approval_transport")
        class _Reg:
            def __init__(self, name=None, present=None, plugin_id=None, profile_home=None):
                self.name = name
                self.present = present
                self.plugin_id = plugin_id
                self.profile_home = profile_home
        stub.RegisteredApprovalTransport = _Reg
        saved_at = sys.modules.get("hermes_cli.approval_transport")
        saved_home = getattr(mod, "get_hermes_home", None)
        obj = object.__new__(owner_cls)
        _mgr = types.SimpleNamespace(_approval_transports={}, _track_registration=lambda *a, **kw: None)
        obj._manager = _mgr
        obj.manifest = types.SimpleNamespace(name="plug1", key="plug1")
        obj._approval_transports = _mgr._approval_transports
        try:
            sys.modules["hermes_cli.approval_transport"] = stub
            if saved_home is not None:
                mod.get_hermes_home = lambda: Path("/home/u/.hermes")
            try:
                obj.register_approval_transport(fx.get("name") or "mytransport", lambda: True)
                return ",".join(sorted(obj._approval_transports.keys()))
            except ValueError:
                return "raise:ValueError"
        finally:
            if saved_at is None:
                sys.modules.pop("hermes_cli.approval_transport", None)
            else:
                sys.modules["hermes_cli.approval_transport"] = saved_at
            if saved_home is not None:
                mod.get_hermes_home = saved_home

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
