'''twin for hermes_cli/web_server.py:_normalise_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_normalise_prefix"
    C_FN = "wsd39_normalise_prefix_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.web_server_dashboard as _dash
        import hermes_cli.dashboard_auth.prefix as _prefix
        _orig = getattr(_prefix, "normalise_prefix", None)
        if _orig is not None:
            _prefix.normalise_prefix = lambda raw: fx.get("normalized") or ""
        try:
            return _dash._normalise_prefix(fx.get("raw"))
        finally:
            if _orig is not None:
                _prefix.normalise_prefix = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
