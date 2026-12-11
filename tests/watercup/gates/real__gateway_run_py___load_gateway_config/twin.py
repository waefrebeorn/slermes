'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_load_gateway_config'
    C_FN='cc1022_load_gateway_config_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, sys as _sys, pathlib as _pl
        _fake=_types.ModuleType('hermes_cli.config_effective'); _fake.load_user_config_effective=lambda p: {}
        _saved=_sys.modules.get('hermes_cli.config_effective'); _sys.modules['hermes_cli.config_effective']=_fake
        try:
            _r=mod._load_gateway_config(_pl.Path('nope.yaml'))
            return str(_r)
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.config_effective',None)
            else: _sys.modules['hermes_cli.config_effective']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
