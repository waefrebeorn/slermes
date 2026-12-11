'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_handle_rollback_command'
    C_FN='cc890_handle_rollback_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_checkpoint_manager=lambda lines: None)
        _r=mod.CLICommandsMixin._handle_rollback_command(_self,'/rollback')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
