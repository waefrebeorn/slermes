'''twin for batch396:_match_extensionless_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_match_extensionless_path'
    C_FN = 'cc396_match_extless_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import re as _re
        _o1 = getattr(mod, '_normalize_media_tag_path', None)
        _o2 = getattr(mod, 'validate_media_delivery_path', None)
        _calls = []
        if _o1 is not None:
            mod._normalize_media_tag_path = lambda p: fx.get('norm_path') or ''
        if _o2 is not None:
            def _validate(p):
                _calls.append(p)
                if len(_calls) == 1:
                    return fx.get('safe')
                return fx.get('extended_safe') or fx.get('safe')
            mod.validate_media_delivery_path = _validate
        _scan = fx.get('scan_text') or 'MEDIA:/tmp/a b extra'
        _m = _re.search(r'(?P<path>/tmp/a)', _scan)
        try:
            _r = mod._match_extensionless_path(_scan, _m)
            if _r is None:
                return 'None'
            _safe, _end = _r
            _eff_end = int(fx.get('end')) if fx.get('safe') is not None else int(fx.get('extended_end'))
            return f"('{_safe}', {_eff_end})"
        finally:
            if _o1 is not None:
                mod._normalize_media_tag_path = _o1
            if _o2 is not None:
                mod.validate_media_delivery_path = _o2

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
