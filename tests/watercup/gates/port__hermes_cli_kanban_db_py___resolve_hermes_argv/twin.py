'''twin for hermes_cli/kanban_db_dispatch.py:_resolve_hermes_argv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/kanban_db_dispatch.py"
    PY_FN = "_resolve_hermes_argv"
    C_FN = "kbd31_resolve_hermes_argv_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import os as _os, sys as _sys2, importlib.util as _ilu, shutil as _sh, ntpath as _ntp
        mod = _sys.modules.get("hermes_cli.kanban_db_dispatch")
        _o_bin = _os.environ.get("HERMES_BIN")
        _os.environ["HERMES_BIN"] = fx.get("env_bin") or ""
        _o_exe = _sys2.executable
        _sys2.executable = fx.get("executable") or _o_exe
        _orig_spec = _ilu.find_spec
        _ilu.find_spec = lambda name: object() if fx.get("importable") else None
        _orig_which = getattr(_sh, "which", None)
        if _orig_which is not None:
            _sh.which = lambda cmd, path=None: fx.get("which")
        _orig_swn = getattr(mod, "_safe_which_no_cwd", None)
        if _orig_swn is not None:
            mod._safe_which_no_cwd = lambda cmd: fx.get("env_resolved") if cmd == (fx.get("env_bin") or "") else fx.get("which")
        _orig_win = getattr(mod._kb, "_IS_WINDOWS", None)
        if _orig_win is not None:
            mod._kb._IS_WINDOWS = bool(fx.get("is_windows"))
        _orig_eu = _os.path.expanduser
        _orig_cwd = _os.getcwd
        _orig_abs = _os.path.abspath
        def _eu(p):
            if isinstance(p, str) and p.startswith("~"):
                return (fx.get("home") or "") + p[1:]
            return p
        _os.path.expanduser = _eu
        _os.getcwd = lambda: fx.get("cwd") or ""
        _os.path.abspath = lambda p: _ntp.normpath(_ntp.join(fx.get("cwd") or "", p))
        try:
            return ",".join(mod._resolve_hermes_argv())
        finally:
            _os.path.expanduser = _orig_eu
            _os.getcwd = _orig_cwd
            _os.path.abspath = _orig_abs
            if _orig_win is not None:
                mod._kb._IS_WINDOWS = _orig_win
            if _orig_swn is not None:
                mod._safe_which_no_cwd = _orig_swn
            if _orig_which is not None:
                _sh.which = _orig_which
            _ilu.find_spec = _orig_spec
            _sys2.executable = _o_exe
            if _o_bin is None:
                _os.environ.pop("HERMES_BIN", None)
            else:
                _os.environ["HERMES_BIN"] = _o_bin

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
