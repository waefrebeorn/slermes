'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_windows_scheduled_task_state'
    C_FN='cc618_windows_task_state_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._windows_scheduled_task_state.__globals__
        _saved=_g.get('is_windows'); _g['is_windows']=lambda: bool(fx.get('is_win'))
        try:
            _r=mod._windows_scheduled_task_state('Hermes')
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is not None: _g['is_windows']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
