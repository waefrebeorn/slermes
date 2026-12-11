'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_compose_in_editor'
    C_FN='cc882_compose_in_editor_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, os as _os
        _old=_os.environ.get('VISUAL'); _os.environ['VISUAL']='"unbalanced'
        try:
            _self=_types.SimpleNamespace()
            _r=mod.CLICommandsMixin._compose_in_editor(_self,'seed')
            return str(_r)
        finally:
            if _old is None: _os.environ.pop('VISUAL',None)
            else: _os.environ['VISUAL']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
