'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/relay/adapter.py'
    PY_FN='RelayAdapter._get_media_client'
    C_FN='cc530_get_media_client_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _obj=mod.RelayAdapter.__new__(mod.RelayAdapter)
        _obj._media_client='cached-client' if fx.get('cached') else None
        _rel=_types.ModuleType('gateway.relay')
        def _url():
            if fx.get('raises'): raise RuntimeError('x')
            return fx.get('url')
        _rel.relay_url=_url; _rel.relay_connection_auth=lambda: ('gid','secret')
        _med=_types.ModuleType('gateway.relay.media'); _med.media_base_url=lambda u: u
        _s1=_sys.modules.get('gateway.relay'); _s2=_sys.modules.get('gateway.relay.media')
        _sys.modules['gateway.relay']=_rel; _sys.modules['gateway.relay.media']=_med
        _o1=getattr(mod,'RelayMediaClient',None)
        class _CMC:
            def __init__(self,url,gid,secret): self.enabled=bool(fx.get('enabled'))
        if _o1 is not None: mod.RelayMediaClient=_CMC
        try:
            _r=_obj._get_media_client()
            if _r is None: return 'None'
            return 'cached-client' if fx.get('cached') else 'new-client'
        finally:
            if _s1 is None: _sys.modules.pop('gateway.relay',None)
            else: _sys.modules['gateway.relay']=_s1
            if _s2 is None: _sys.modules.pop('gateway.relay.media',None)
            else: _sys.modules['gateway.relay.media']=_s2
            if _o1 is not None: mod.RelayMediaClient=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
