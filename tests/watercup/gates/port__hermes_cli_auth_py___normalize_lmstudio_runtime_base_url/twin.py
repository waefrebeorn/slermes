'''twin for hermes_cli/auth.py:_normalize_lmstudio_runtime_base_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_normalize_lmstudio_runtime_base_url"
    C_FN = "au_normalize_lmstudio_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        return mod._normalize_lmstudio_runtime_base_url(fx.get("base_url") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
