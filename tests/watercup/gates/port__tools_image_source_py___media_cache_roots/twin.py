'''twin for tools/image_source.py:_media_cache_roots.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/image_source.py'
    PY_FN = '_media_cache_roots'
    C_FN = 'is44_media_cache_roots_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.image_source')
        import hermes_constants as _hc
        from pathlib import Path as _P
        _o1 = _hc.get_hermes_home
        _o2 = getattr(mod, "_MEDIA_CACHE_SUBDIRS", None)
        _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        if _o2 is not None:
            mod._MEDIA_CACHE_SUBDIRS = [s.replace(chr(92), "/") for s in (fx.get("subdirs") or [])]
        try:
            r = mod._media_cache_roots()
        finally:
            _hc.get_hermes_home = _o1
            if _o2 is not None:
                mod._MEDIA_CACHE_SUBDIRS = _o2
        return ",".join(str(x).replace("/", chr(92)) for x in r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
