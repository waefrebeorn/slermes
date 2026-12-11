'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_refuse_update_for_contended_shims'
    C_FN='cc797_refuse_update_for_contended_shims_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._refuse_update_for_contended_shims.__globals__
        _old=_g.get('stop_historical_updater')
        _g['stop_historical_updater']=lambda *a,**k: None
        try:
            mod._refuse_update_for_contended_shims(RuntimeError('x'))
            return 'done'
        finally: _g['stop_historical_updater']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
