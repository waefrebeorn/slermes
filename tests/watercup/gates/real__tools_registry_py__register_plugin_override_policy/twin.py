'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='tools/registry.py'
    PY_FN='register_plugin_override_policy'
    C_FN='cc720_register_plugin_override_policy_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _r=mod.ToolRegistry().register_plugin_override_policy('plugins.x',bool(fx.get('allowed')))
        return str(getattr(_r,'allowed',_r))

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
