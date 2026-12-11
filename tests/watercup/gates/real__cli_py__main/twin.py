'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='main'
    C_FN='cc790_main_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.main.__globals__
        _old=_g.get('_run_legacy_gateway')
        _g['_run_legacy_gateway']=lambda: None
        try:
            mod.main(gateway=True)
            return 'done'
        finally: _g['_run_legacy_gateway']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
