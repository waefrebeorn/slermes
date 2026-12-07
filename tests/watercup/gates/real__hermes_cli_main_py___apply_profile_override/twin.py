"""twin for hermes_cli/main.py:_apply_profile_override."""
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
    PY_FN = "_apply_profile_override"
    C_FN = "_apply_profile_override"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os, tempfile
        import hermes_cli._parser as _parser_mod
        import hermes_constants as _const_mod
        td = Path(tempfile.mkdtemp())
        root = td
        (root / "profiles" / (fx.get("profile_name") or "work")).mkdir(parents=True, exist_ok=True)
        prof_stub = types.ModuleType("hermes_cli.profiles")
        prof_stub.resolve_profile_env = lambda name: str(root / "profiles" / name)
        saved_prof_mod = sys.modules.get("hermes_cli.profiles")
        saved_scan = _parser_mod.scan_profile_flag
        saved_root = _const_mod.get_default_hermes_root
        saved_argv = sys.argv
        saved_env = _os.environ.get("HERMES_HOME")
        saved_sup = getattr(mod, "_under_gateway_supervisor", None)
        saved_fast = getattr(mod, "_startup_fast", None)
        saved_s6 = getattr(mod, "_s6_supervised_gateway_run", None)
        try:
            _parser_mod.scan_profile_flag = lambda argv: (fx.get("profile_name"), fx.get("consume") or 0, fx.get("profile_index") or 0)
            _const_mod.get_default_hermes_root = lambda: root
            sys.modules["hermes_cli.profiles"] = prof_stub
            sys.argv = ["hermes"] + list(fx.get("argv") or [])
            if fx.get("hermes_home_env") is not None:
                _os.environ["HERMES_HOME"] = fx.get("hermes_home_env")
            else:
                _os.environ.pop("HERMES_HOME", None)
            if saved_sup is not None:
                mod._under_gateway_supervisor = lambda argv: False
            if saved_fast is not None:
                mod._startup_fast = types.SimpleNamespace(is_desktop_ssh_backend_argv=lambda argv: False)
            if saved_s6 is not None:
                mod._s6_supervised_gateway_run = lambda argv: False
            self._fn()
            home = _os.environ.get("HERMES_HOME", "")
            home_n = home.replace(str(root), "@ROOT@").replace("\\", "/")
            prof = fx.get("profile_name")
            return "%s|%s" % (home_n, prof if prof else "none")
        finally:
            if saved_prof_mod is None:
                sys.modules.pop("hermes_cli.profiles", None)
            else:
                sys.modules["hermes_cli.profiles"] = saved_prof_mod
            _parser_mod.scan_profile_flag = saved_scan
            _const_mod.get_default_hermes_root = saved_root
            sys.argv = saved_argv
            if saved_env is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = saved_env
            if saved_sup is not None:
                mod._under_gateway_supervisor = saved_sup
            if saved_fast is not None:
                mod._startup_fast = saved_fast
            if saved_s6 is not None:
                mod._s6_supervised_gateway_run = saved_s6

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
