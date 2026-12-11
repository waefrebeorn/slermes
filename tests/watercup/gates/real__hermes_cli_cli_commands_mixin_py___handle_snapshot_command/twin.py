'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_handle_snapshot_command'
    C_FN='cc892_handle_snapshot_command_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_snapshot_list=lambda parts: None,_snapshot_create=lambda parts: None,_snapshot_restore=lambda parts: None,_snapshot_prune=lambda parts: None)
        _r=mod.CLICommandsMixin._handle_snapshot_command(_self,'/snapshot')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
