'''twin for hermes_cli/auth_xai.py:_xai_oauth_state_has_usable_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth_xai.py"
    PY_FN = "_xai_oauth_state_has_usable_tokens"
    C_FN = "xai_oauth_state_has_usable_tokens"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth_xai")
        return "true" if mod._xai_oauth_state_has_usable_tokens(fx.get("state")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
