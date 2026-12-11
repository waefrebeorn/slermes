'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_dispatch_via_service_manager_if_s6'
    C_FN='cc608_dispatch_s6_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.service_manager')
        _fake.GatewayNotRegisteredError=type('GatewayNotRegisteredError',(Exception,),{})
        _fake.detect_service_manager=lambda: str(fx.get('mgr'))
        _fake.get_service_manager=lambda: None
        _fake.register_unregistered_profile_gateway=lambda mgr,profile: False
        _saved=_sys.modules.get('hermes_cli.service_manager'); _sys.modules['hermes_cli.service_manager']=_fake
        try: return str(mod._dispatch_via_service_manager_if_s6('start'))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.service_manager',None)
            else: _sys.modules['hermes_cli.service_manager']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
