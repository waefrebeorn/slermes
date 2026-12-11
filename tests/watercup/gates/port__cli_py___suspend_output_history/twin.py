'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_suspend_output_history'
    C_FN='cc783_suspend_output_history_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._suspend_output_history.__globals__
        import sys as _sys3
        _real3=_sys3.modules.get('cli')
        _g['_OUTPUT_HISTORY_SUPPRESSED']=False; mod.__dict__['_OUTPUT_HISTORY_SUPPRESSED']=False
        if _real3 is not None: _real3.__dict__['_OUTPUT_HISTORY_SUPPRESSED']=False
        with mod._suspend_output_history():
            _inside=str((_real3.__dict__.get('_OUTPUT_HISTORY_SUPPRESSED') if _real3 is not None else _g.get('_OUTPUT_HISTORY_SUPPRESSED')))
        return _inside+'|'+str((_real3.__dict__.get('_OUTPUT_HISTORY_SUPPRESSED') if _real3 is not None else _g.get('_OUTPUT_HISTORY_SUPPRESSED')))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
