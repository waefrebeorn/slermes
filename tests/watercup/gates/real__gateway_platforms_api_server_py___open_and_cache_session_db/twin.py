'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/api_server.py'
    PY_FN='_open_and_cache_session_db'
    C_FN='cc689_open_and_cache_session_db_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _self=_types.SimpleNamespace(gateway_runner=None,_session_db_cache_closed=True,_session_db_cache_lock=_th.Lock(),_home_stores={})
        _r=mod.APIServerAdapter._open_and_cache_session_db(_self,'/home/x')
        return 'None' if _r is None else 'found'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
