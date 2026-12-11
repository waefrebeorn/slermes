'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_windows_scheduled_task_supervises'
    C_FN='cc618_windows_task_supervises_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._windows_scheduled_task_supervises.__globals__
        _saved=_g.get('_windows_scheduled_task_state'); _g['_windows_scheduled_task_state']=lambda task_name: fx.get('state')
        try: return str(mod._windows_scheduled_task_supervises('Hermes'))
        finally:
            if _saved is not None: _g['_windows_scheduled_task_state']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
