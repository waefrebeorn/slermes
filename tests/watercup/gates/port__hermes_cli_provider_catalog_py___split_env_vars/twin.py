'''twin for hermes_cli/provider_catalog.py:_split_env_vars.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/provider_catalog.py"
    PY_FN = "_split_env_vars"
    C_FN = "pc36_split_env_vars_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.provider_catalog")
        _orig = getattr(mod, "_is_url_var", None)
        if _orig is not None:
            mod._is_url_var = lambda v: v in (fx.get("url_vars") or [])
        try:
            _keys, _url = mod._split_env_vars(tuple(fx.get("env_vars") or []))
            return ",".join(_keys) + "|" + _url
        finally:
            if _orig is not None:
                mod._is_url_var = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
