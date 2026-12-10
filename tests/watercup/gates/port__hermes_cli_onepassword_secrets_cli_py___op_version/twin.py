'''twin for hermes_cli/onepassword_secrets_cli.py:cli_version.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/onepassword_secrets_cli.py"
    PY_FN = "cli_version"
    C_FN = "op35_version_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import subprocess as _sp
        import types as _types
        from pathlib import Path as _P
        mod = _sys.modules.get("hermes_cli.onepassword_secrets_cli")
        _orig_run = getattr(_sp, "run", None)
        _orig_env = getattr(mod, "secret_cli_env", None)
        if fx.get("raises"):
            def _boom(*a, **k):
                raise OSError("missing binary")
            if _orig_run is not None:
                _sp.run = _boom
        else:
            _res = _types.SimpleNamespace(returncode=fx.get("rc") or 0, stdout=fx.get("stdout"), stderr=fx.get("stderr"))
            if _orig_run is not None:
                _sp.run = lambda *a, **k: _res
        if _orig_env is not None:
            mod.secret_cli_env = lambda: {}
        try:
            return mod.cli_version(_P("op"))
        finally:
            if _orig_run is not None:
                _sp.run = _orig_run
            if _orig_env is not None:
                mod.secret_cli_env = _orig_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
