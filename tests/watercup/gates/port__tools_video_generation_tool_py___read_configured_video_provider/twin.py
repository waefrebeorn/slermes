'''twin for tools/video_generation_tool.py:_read_configured_video_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/video_generation_tool.py'
    PY_FN = '_read_configured_video_provider'
    C_FN = 'vg47_read_configured_video_provider_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _g = mod._read_configured_video_provider.__globals__
        _o = _g.get("_read_video_gen_key")
        if _o is not None:
            _g["_read_video_gen_key"] = lambda k: fx.get("value") if k == "provider" else "WRONGKEY:" + str(k)
        try:
            r = mod._read_configured_video_provider()
        finally:
            if _o is not None:
                _g["_read_video_gen_key"] = _o
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
