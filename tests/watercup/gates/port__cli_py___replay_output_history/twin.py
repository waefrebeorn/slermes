'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_replay_output_history'
    C_FN='cc775_replay_output_history_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._replay_output_history.__globals__
        _old=_g.get('_OUTPUT_HISTORY_ENABLED')
        _g['_OUTPUT_HISTORY_ENABLED']=False
        try:
            mod._replay_output_history()
            return 'done'
        finally: _g['_OUTPUT_HISTORY_ENABLED']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
