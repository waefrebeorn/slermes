'''twin for gateway/channel_directory.py:format_directory_for_display.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/channel_directory.py"
    PY_FN = "format_directory_for_display"
    C_FN = "cd_format_directory_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.channel_directory")
        return mod.format_directory_for_display(fx.get("platforms"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
