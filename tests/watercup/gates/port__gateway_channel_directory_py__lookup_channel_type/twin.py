'''twin for gateway/channel_directory.py:lookup_channel_type.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/channel_directory.py"
    PY_FN = "lookup_channel_type"
    C_FN = "cd_lookup_channel_type_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.channel_directory")
        orig = getattr(mod, "load_directory", None)
        if orig is not None:
            mod.load_directory = lambda: (fx.get("directory") or {})
        try:
            r = mod.lookup_channel_type(fx.get("platform_name") or "", fx.get("chat_id") or "")
            return "null" if r is None else r
        finally:
            if orig is not None:
                mod.load_directory = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
