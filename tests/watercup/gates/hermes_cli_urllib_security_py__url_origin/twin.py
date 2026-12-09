'''twin for hermes_cli/urllib_security.py:url_origin.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/urllib_security.py"
    PY_FN = "url_origin"
    C_FN = "us_url_origin_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.urllib_security")
        try:
            s, h, p = mod.url_origin(fx.get("url") or "")
            return "%s|%s|%s" % (s, h, "null" if p is None else p)
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
