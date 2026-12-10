'''twin for tools/image_source.py:_http_block_reason.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/image_source.py'
    PY_FN = '_http_block_reason'
    C_FN = 'is44_http_block_reason_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.image_source')
        import utils.url_safety as _us
        import tools.website_policy as _wp
        _o1 = getattr(_us, "is_safe_url", None)
        _o2 = getattr(_wp, "check_website_access", None)
        if _o1:
            _us.is_safe_url = lambda u: bool(fx.get("safe"))
        if _o2:
            _wp.check_website_access = lambda u: fx.get("blocked")
        try:
            r = mod._http_block_reason(fx.get("url") or "")
        finally:
            if _o1:
                _us.is_safe_url = _o1
            if _o2:
                _wp.check_website_access = _o2
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
