"""twin for hermes_cli/cli_commands_mixin.py:_handle_pet_command."""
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
    PY_FN = "_handle_pet_command"
    C_FN = "_handle_pet_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_pet_command" in vars(_v):
                owner_cls = _v
                break
        _stub = types.ModuleType("agent.pet.store")
        _saved = sys.modules.get("agent.pet.store")
        sys.modules["agent.pet.store"] = _stub
        _stub = types.ModuleType("agent.pet.manifest")
        class ManifestError(Exception):
            pass
        _stub.ManifestError = ManifestError
        _saved = sys.modules.get("agent.pet.manifest")
        sys.modules["agent.pet.manifest"] = _stub
        _stub = types.ModuleType("hermes_cli.pets")
        _stub._set_active = lambda *a, **kw: None
        _stub._set_enabled = lambda *a, **kw: None
        _stub.print_pet_gallery = lambda *a, **kw: None
        _stub.set_pet_scale = lambda *a, **kw: (True, None)
        _stub.toggle_pet_display = lambda: (True, 'Pip', None)
        _saved = sys.modules.get("hermes_cli.pets")
        sys.modules["hermes_cli.pets"] = _stub
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        try:
            with _cl.redirect_stdout(_buf):
                obj._handle_pet_command(fx.get("cmd") or "/pet toggle")
            return "pip" if "Pip" in _buf.getvalue() else "other:%s" % _buf.getvalue()[:40]
        finally:
            pass


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
