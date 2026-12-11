'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='no_cache_check_fn'
    C_FN='cc720_no_cache_check_fn_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _fn=lambda: True
        _r=mod.no_cache_check_fn(_fn)
        return str(_r())+'|'+str(_fn in mod._NO_CACHE_CHECK_FNS)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
