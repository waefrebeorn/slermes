'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='find_spec'
    C_FN='cc783_find_spec_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o=object.__new__(mod._AsyncHttpxDelNeuter); _o._armed=False
        _r=mod._AsyncHttpxDelNeuter.find_spec(_o,'other.module')
        return 'None' if _r is None else str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
