'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/models.py'
    PY_FN='_read_nous_recommended_disk'
    C_FN='cc814_read_nous_recommended_disk_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._read_nous_recommended_disk.__globals__
        _olds={}
        for _k,_v in [('_read_json_cache',lambda *a,**k: {}),('_nous_recommended_disk_path',lambda: 'x')]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod._read_nous_recommended_disk('base1')
            return 'None' if _r is None else str(_r)
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
