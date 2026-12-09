'''twin for hermes_cli/urllib_security.py:_CrossOriginRequestSanitizer._sanitize.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/urllib_security.py"
    PY_FN = "_CrossOriginRequestSanitizer._sanitize"
    C_FN = "us_sanitize_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.urllib_security")
        import urllib.request as _ureq
        import types as _types
        inst = mod._CrossOriginRequestSanitizer.__new__(mod._CrossOriginRequestSanitizer)
        inst._original_origin = mod.url_origin(fx.get("original_url") or "")
        req = _ureq.Request(fx.get("url") or "")
        req.headers = {}
        for _k, _v in (fx.get("headers") or {}).items():
            req.add_header(_k, _v)
        mod._CrossOriginRequestSanitizer._sanitize(inst, req)
        kept = [str(_k).lower() for _k, _v in req.header_items()]
        return ",".join(kept)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
