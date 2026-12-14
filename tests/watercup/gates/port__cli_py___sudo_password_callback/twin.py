'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_modal_mixin.py'
    PY_FN='_sudo_password_callback'
    C_FN='cc784_sudo_password_callback_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_capture_modal_input_snapshot=lambda: None,_restore_modal_input_snapshot=lambda: None,_ring_bell=lambda **k: None,_paint_now=lambda: None,_poll_modal_queue=lambda q,a,refresh=0: 'pw')
        _r=mod.HermesCLI._sudo_password_callback(_self)
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
