'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_run_cleanup'
    C_FN='cc774_run_cleanup_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._run_cleanup.__globals__
        _old=_g.get('_cleanup_done')
        _g['_cleanup_done']=True
        try:
            mod._run_cleanup()
            return 'done'
        finally: _g['_cleanup_done']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
