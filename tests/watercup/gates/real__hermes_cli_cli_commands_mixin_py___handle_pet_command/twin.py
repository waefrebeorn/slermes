'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_handle_pet_command'
    C_FN='cc889_handle_pet_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, hermes_cli.pets as _pets
        _old=_pets.toggle_pet_display; _pets.toggle_pet_display=lambda: (False,None,None)
        try:
            _self=_types.SimpleNamespace()
            _r=mod.CLICommandsMixin._handle_pet_command(_self,'/pet')
            return str(_r)
        finally: _pets.toggle_pet_display=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
