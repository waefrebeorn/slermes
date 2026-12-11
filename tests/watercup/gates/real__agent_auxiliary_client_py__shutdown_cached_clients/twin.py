'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='shutdown_cached_clients'
    C_FN='cc468_shutdown_cached_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _closes=[]
        class _Loop:
            def __init__(self,c): self._c=c
            def is_closed(self): return self._c
        _cache={}
        for _name,_closed,_has in fx.get('entries') or []:
            _cache[_name]=( _types.SimpleNamespace(name=_name), None, _Loop(_closed) if _has else None)
        _o1=getattr(mod,'_client_cache',None); _o2=getattr(mod,'_client_cache_lock',None); _o3=getattr(mod,'_close_cached_client',None)
        mod._client_cache=dict(_cache); mod._client_cache_lock=_th.Lock()
        if _o3 is not None:
            def _close(client,close_async=False): _closes.append((client.name,bool(close_async)))
            mod._close_cached_client=_close
        try:
            mod.shutdown_cached_clients()
            return str(sorted(_closes))
        finally:
            if _o1 is not None: mod._client_cache=_o1
            if _o2 is not None: mod._client_cache_lock=_o2
            if _o3 is not None: mod._close_cached_client=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
