'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='register_approval_transport'
    C_FN='cc844_register_approval_transport_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        try:
            mod.PluginManager.register_approval_transport(_types.SimpleNamespace(_approval_transports={}),'builtin',lambda: None,plugin_id='p1')
            return 'no-raise'
        except ValueError:
            return 'raised:ValueError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
