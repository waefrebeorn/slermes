'''twin for batch369:strip_media_directives_for_display.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = 'strip_media_directives_for_display'
    C_FN = 'cc369_strip_media_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        _o1 = getattr(mod, '_strip_media_tag_directives', None)
        if _o1 is not None:
            mod._strip_media_tag_directives = lambda text: fx.get('stripped') or ''
        try:
            return mod.BasePlatformAdapter.strip_media_directives_for_display(fx.get('text') or '')
        finally:
            if _o1 is not None:
                mod._strip_media_tag_directives = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
