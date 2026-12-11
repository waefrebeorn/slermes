'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/base.py'
    PY_FN='_media_delivery_recency_seconds'
    C_FN='cc444_media_recency_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _mp=__import__('gateway.media_policy',fromlist=['media_delivery_trust_recent','media_delivery_trust_recent_seconds'])
        _o1=getattr(_mp,'media_delivery_trust_recent',None); _o2=getattr(_mp,'media_delivery_trust_recent_seconds',None)
        _mp.media_delivery_trust_recent=lambda: bool(fx.get('trust'))
        _mp.media_delivery_trust_recent_seconds=lambda: fx.get('custom') or ''
        _o3=getattr(mod,'_MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS',None); mod._MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS=float(fx.get('default') or 0)
        try: return str(mod._media_delivery_recency_seconds())
        finally:
            if _o1 is not None: _mp.media_delivery_trust_recent=_o1
            if _o2 is not None: _mp.media_delivery_trust_recent_seconds=_o2
            if _o3 is not None: mod._MEDIA_DELIVERY_TRUST_RECENT_DEFAULT_SECONDS=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
