'''twin for hermes_cli/relaunch.py:build_relaunch_argv.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/relaunch.py"
    PY_FN = "build_relaunch_argv"
    C_FN = "rl36_build_relaunch_argv_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.relaunch")
        _o1 = getattr(mod, "resolve_hermes_bin", None)
        _o2 = getattr(mod, "_extract_inherited_flags", None)
        _orig_exe = _sys.executable
        _orig_argv = list(_sys.argv)
        if _o1 is not None: mod.resolve_hermes_bin = lambda: fx.get("bin")
        if _o2 is not None: mod._extract_inherited_flags = lambda src: list(fx.get("inherited") or [])
        _sys.executable = fx.get("executable") or ""
        _sys.argv = ["hermes"] + list(fx.get("argv") or [])
        try:
            return _json.dumps(mod.build_relaunch_argv(list(fx.get("extra") or []), preserve_inherited=bool(fx.get("preserve"))))
        finally:
            if _o1 is not None: mod.resolve_hermes_bin = _o1
            if _o2 is not None: mod._extract_inherited_flags = _o2
            _sys.executable = _orig_exe
            _sys.argv = _orig_argv

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
