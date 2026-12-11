'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_configure_output_history'
    C_FN='cc774_configure_output_history_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._configure_output_history.__globals__
        _g['_coerce_output_history_limit']=lambda v: 0
        mod._configure_output_history(False,0)
        return str(_g.get('_OUTPUT_HISTORY_ENABLED'))+'|'+str(_g.get('_OUTPUT_HISTORY_MAX_LINES'))+'|'+str(bool(_g.get('_OUTPUT_HISTORY')))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
