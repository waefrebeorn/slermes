'''twin for batch369:_media_delivery_recency_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/platforms/base.py'
    PY_FN = '_media_delivery_recency_seconds'
    C_FN = 'cc369_recency_seconds_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import gateway.media_policy as _mp
        _o1 = getattr(_mp, 'media_delivery_trust_recent', None)
        _o2 = getattr(_mp, 'media_delivery_trust_recent_seconds', None)
        _o3 = getattr(mod, '_MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS', None)
        _o4 = getattr(mod, '_or_default', None)
        if _o1 is not None:
            _mp.media_delivery_trust_recent = lambda: bool(fx.get('trust'))
        if _o2 is not None:
            _mp.media_delivery_trust_recent_seconds = lambda: fx.get('custom') or ''
        if _o3 is not None:
            mod._MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS = float(fx.get('default') or 0)
        try:
            return str(mod._media_delivery_recency_seconds())
        finally:
            if _o1 is not None:
                _mp.media_delivery_trust_recent = _o1
            if _o2 is not None:
                _mp.media_delivery_trust_recent_seconds = _o2
            if _o3 is not None:
                mod._MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
