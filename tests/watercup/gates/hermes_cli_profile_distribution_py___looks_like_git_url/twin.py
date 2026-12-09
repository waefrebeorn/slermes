'''twin for hermes_cli/profile_distribution.py:_looks_like_git_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profile_distribution.py"
    PY_FN = "_looks_like_git_url"
    C_FN = "pd_looks_like_git_url_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.profile_distribution")
        return "true" if mod._looks_like_git_url(fx.get("s") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
