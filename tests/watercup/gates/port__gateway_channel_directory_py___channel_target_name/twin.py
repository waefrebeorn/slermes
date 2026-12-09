'''twin for gateway/channel_directory.py:_channel_target_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/channel_directory.py"
    PY_FN = "_channel_target_name"
    C_FN = "cd_channel_target_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.channel_directory")
        return mod._channel_target_name(fx.get("platform_name") or "", fx.get("channel") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
