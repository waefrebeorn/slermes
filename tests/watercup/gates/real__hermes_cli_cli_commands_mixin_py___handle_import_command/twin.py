"""twin for hermes_cli/cli_commands_mixin.py:_handle_import_command."""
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
    PY_FN = "_handle_import_command"
    C_FN = "_handle_import_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_import_command" in vars(_v):
                owner_cls = _v
                break
        stub = types.ModuleType("hermes_cli.profiles")
        stub.check_alias_collision = lambda *a, **kw: None
        stub.create_wrapper_script = lambda *a, **kw: None
        stub.import_profile = lambda *a, **kw: Path("/profiles/x")
        saved_prof = sys.modules.get("hermes_cli.profiles")
        import io as _io, contextlib as _cl
        _buf = _io.StringIO()
        obj = object.__new__(owner_cls)
        try:
            sys.modules["hermes_cli.profiles"] = stub
            with _cl.redirect_stdout(_buf):
                obj._handle_import_command(fx.get("command") or "/import")
            return "usage" if "import" in _buf.getvalue().lower() else "other:%s" % _buf.getvalue()[:40]
        finally:
            if saved_prof is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_prof

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
