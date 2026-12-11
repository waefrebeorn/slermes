'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='agent/auxiliary_client.py'
    PY_FN='_create_with_progress'
    C_FN='cc871_create_with_progress_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._create_with_progress.__globals__
        _old=_g.get('_create_with_progress_once'); _g['_create_with_progress_once']=lambda *a,**k: 'resp1'
        try:
            _r=mod._create_with_progress(object(),{'model':'m1'},'task1')
            return str(_r)
        finally: _g['_create_with_progress_once']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
