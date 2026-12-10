'''twin for hermes_cli/web_server.py:_truncate_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_truncate_token"
    C_FN = "wso40_truncate_token_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_oauth as _oa
        _v = fx.get("value")
        if fx.get("callable"):
            _v = lambda: "secret"
        return _oa._truncate_token(_v, fx.get("visible") if isinstance(fx.get("visible"), int) else 6)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
