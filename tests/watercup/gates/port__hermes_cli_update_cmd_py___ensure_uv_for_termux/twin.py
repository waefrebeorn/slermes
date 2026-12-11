'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd.py'
    PY_FN='_ensure_uv_for_termux'
    C_FN='cc795_ensure_uv_for_termux_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._ensure_uv_for_termux.__globals__
        _old=_g.get('stop_historical_updater')
        _g['stop_historical_updater']=lambda *a,**k: None
        try:
            mod._ensure_uv_for_termux(['pip'])
            return 'done'
        finally: _g['stop_historical_updater']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
