'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_modal_mixin.py'
    PY_FN='_secret_capture_callback'
    C_FN='cc779_secret_capture_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.HermesCLI._secret_capture_callback.__globals__
        _old=_g.get('prompt_for_secret')
        _g['prompt_for_secret']=lambda s,v,p,md=None: {'v':1}
        _self=_types.SimpleNamespace(_capture_modal_input_snapshot=lambda: None,_restore_modal_input_snapshot=lambda: None,_paint_now=lambda: None)
        try:
            _r=mod.HermesCLI._secret_capture_callback(_self,'V','prompt?')
            return str(_r)
        finally: _g['prompt_for_secret']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
