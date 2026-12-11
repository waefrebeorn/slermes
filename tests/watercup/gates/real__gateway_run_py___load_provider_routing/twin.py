'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='GatewayRunner._load_provider_routing'
    C_FN='cc1023_load_provider_routing_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys
        _fake=_types.ModuleType('hermes_cli.config_effective'); _fake.load_user_config_effective=lambda p: {}
        _saved=_sys.modules.get('hermes_cli.config_effective'); _sys.modules['hermes_cli.config_effective']=_fake
        _old=getattr(mod,'_gateway_config_home',None)
        try:
            _r=mod.GatewayRunner._load_provider_routing()
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.config_effective',None)
            else: _sys.modules['hermes_cli.config_effective']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
