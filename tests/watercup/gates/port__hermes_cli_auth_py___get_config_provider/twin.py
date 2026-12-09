'''twin for hermes_cli/auth.py:_get_config_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_get_config_provider"
    C_FN = "au_get_config_provider_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _orig = mod.read_raw_config
        if fx.get("raises"):
            def _boom():
                raise RuntimeError("cfg boom")
            mod.read_raw_config = _boom
        else:
            mod.read_raw_config = lambda: fx.get("config")
        try:
            r = mod._get_config_provider()
        finally:
            mod.read_raw_config = _orig
        return "null" if r is None else r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
