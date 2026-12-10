'''twin for tools/managed_tool_gateway.py:build_vendor_gateway_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/managed_tool_gateway.py'
    PY_FN = 'build_vendor_gateway_url'
    C_FN = 'mtg44_build_vendor_gateway_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.managed_tool_gateway')
        _env = dict(_os.environ)
        _vk = (fx.get("vendor") or "").upper().replace("-", "_") + "_GATEWAY_URL"
        if fx.get("vendor_env") is None:
            _env.pop(_vk, None)
        else:
            _env[_vk] = fx.get("vendor_env")
        if fx.get("domain_env") is None:
            _env.pop("TOOL_GATEWAY_DOMAIN", None)
        else:
            _env["TOOL_GATEWAY_DOMAIN"] = fx.get("domain_env")
        _orig = _os.getenv
        _os.getenv = lambda k, d=None: _env.get(k, d)
        _o1 = getattr(mod, "_DEFAULT_TOOL_GATEWAY_DOMAIN", None)
        _o2 = getattr(mod, "get_tool_gateway_scheme", None)
        if _o1 is not None:
            mod._DEFAULT_TOOL_GATEWAY_DOMAIN = fx.get("default_domain") or ""
        if _o2:
            mod.get_tool_gateway_scheme = lambda: fx.get("scheme") or "https"
        try:
            r = mod.build_vendor_gateway_url(fx.get("vendor") or "")
        finally:
            _os.getenv = _orig
            if _o1 is not None:
                mod._DEFAULT_TOOL_GATEWAY_DOMAIN = _o1
            if _o2:
                mod.get_tool_gateway_scheme = _o2
        return r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
