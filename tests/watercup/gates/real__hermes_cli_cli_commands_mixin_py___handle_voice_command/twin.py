'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_handle_voice_command'
    C_FN='cc893_handle_voice_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_voice_mode=False,_enable_voice_mode=lambda: None,_disable_voice_mode=lambda: None,_toggle_voice_tts=lambda: None,_show_voice_status=lambda: None)
        _r=mod.CLICommandsMixin._handle_voice_command(_self,'/voice status')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
