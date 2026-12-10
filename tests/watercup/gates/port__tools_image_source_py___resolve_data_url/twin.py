'''twin for tools/image_source.py:_resolve_data_url.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/image_source.py'
    PY_FN = '_resolve_data_url'
    C_FN = 'is44_resolve_data_url_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.image_source')
        mod._MAX_INGEST_BYTES = fx.get("max_ingest", 0)
        try:
            data, declared = mod._resolve_data_url(fx.get("s") or "")
        except Exception as e:
            return "exc:" + type(e).__name__ + ":" + str(e)
        return declared + "|" + data.hex()

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
