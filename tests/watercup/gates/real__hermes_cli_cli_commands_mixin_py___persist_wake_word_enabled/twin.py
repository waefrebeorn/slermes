'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/cli_commands_mixin.py'
    PY_FN='_persist_wake_word_enabled'
    C_FN='cc894_persist_wake_word_enabled_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.CLICommandsMixin._persist_wake_word_enabled.__globals__
        _old=_g.get('_probe')
        _g['_probe']=lambda *a,**k: {'enabled': True}
        try:
            _self=_types.SimpleNamespace()
            _r=mod.CLICommandsMixin._persist_wake_word_enabled(_self,True)
            return str(_r)
        finally: _g['_probe']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
