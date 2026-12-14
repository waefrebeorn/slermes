'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_modal_mixin.py'
    PY_FN='_approval_callback'
    C_FN='cc779_approval_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, threading as _th
        _self=_types.SimpleNamespace(_approval_lock=_th.Lock(),_approval_choices=lambda *a,**k: [],_ring_bell=lambda **k: None,_paint_now=lambda: None,_poll_modal_queue=lambda q,a: 'once',_persist_prompt_summary=lambda *a: None)
        _r=mod.HermesCLI._approval_callback(_self,'ls','desc')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
