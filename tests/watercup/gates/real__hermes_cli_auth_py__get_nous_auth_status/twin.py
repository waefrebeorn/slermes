'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/auth.py'
    PY_FN='get_nous_auth_status'
    C_FN='cc485_nous_status_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j
        _o_cache=getattr(mod,'_nous_auth_status_cache',None)
        _o_key=getattr(mod,'_auth_file_cache_key',None)
        _o_comp=getattr(mod,'_compute_nous_auth_status',None)
        _o_ttl=getattr(mod,'_NOUS_AUTH_STATUS_CACHE_TTL',15.0)
        _now=1000.0
        if _o_key is not None: mod._auth_file_cache_key=lambda: ('k1', 7.0)
        if _o_comp is not None: mod._compute_nous_auth_status=lambda: dict(fx.get('computed') or {})
        mod._NOUS_AUTH_STATUS_CACHE_TTL=float(fx.get('ttl') or 15.0)
        if fx.get('has_cache'):
            _key=('k1',7.0) if fx.get('key_match') else ('other',7.0)
            mod._nous_auth_status_cache=(_now-float(fx.get('age') or 0), _key[0], _key[1], dict(fx.get('cached') or {}))
        else:
            mod._nous_auth_status_cache=None
        import types as _types
        _o_time=getattr(mod,'time',None)
        if _o_time is not None: mod.time=_types.SimpleNamespace(monotonic=lambda: _now)
        try: return _j.dumps(mod.get_nous_auth_status(),sort_keys=True)
        finally:
            mod._nous_auth_status_cache=_o_cache
            if _o_key is not None: mod._auth_file_cache_key=_o_key
            if _o_comp is not None: mod._compute_nous_auth_status=_o_comp
            mod._NOUS_AUTH_STATUS_CACHE_TTL=_o_ttl
            if _o_time is not None: mod.time=_o_time

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
