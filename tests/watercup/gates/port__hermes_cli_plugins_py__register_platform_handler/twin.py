'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins_context.py'
    PY_FN='register_platform_handler'
    C_FN='cc829_register_platform_handler_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_refuse=lambda msg: ValueError(msg))
        try:
            mod.PluginContext.register_platform_handler(_self,'telegram','x')
            return 'no-raise'
        except ValueError:
            return 'raised:ValueError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
