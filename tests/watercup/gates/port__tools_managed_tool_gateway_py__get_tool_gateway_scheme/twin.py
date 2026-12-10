'''twin for tools/managed_tool_gateway.py:get_tool_gateway_scheme.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/managed_tool_gateway.py'
    PY_FN = 'get_tool_gateway_scheme'
    C_FN = 'mtg44_get_tool_gateway_scheme_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.managed_tool_gateway')
        _env = dict(_os.environ)
        if fx.get("env") is None:
            _env.pop("TOOL_GATEWAY_SCHEME", None)
        else:
            _env["TOOL_GATEWAY_SCHEME"] = fx.get("env")
        _orig = _os.getenv
        _os.getenv = lambda k, d=None: _env.get(k, d)
        _o2 = getattr(mod, "_DEFAULT_TOOL_GATEWAY_SCHEME", None)
        if _o2 is not None:
            mod._DEFAULT_TOOL_GATEWAY_SCHEME = fx.get("default_scheme") or "https"
        try:
            r = mod.get_tool_gateway_scheme()
        except Exception as e:
            return "exc:" + type(e).__name__ + ":" + str(e)
        finally:
            _os.getenv = _orig
            if _o2 is not None:
                mod._DEFAULT_TOOL_GATEWAY_SCHEME = _o2
        return r

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
