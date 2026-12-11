'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='systemd_install'
    C_FN='cc625_systemd_install_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fake=_types.ModuleType('hermes_cli.gateway_service_owner')
        _fake.unit_belongs_to_caller=lambda unit_path,system,action,run_as_user=None: bool(fx.get('belongs'))
        _saved=_sys.modules.get('hermes_cli.gateway_service_owner'); _sys.modules['hermes_cli.gateway_service_owner']=_fake
        _g=mod.systemd_install.__globals__
        _saved2=_g.get('get_systemd_unit_path'); _g['get_systemd_unit_path']=lambda system=False: _pl.Path('C:/unit.service')
        try:
            mod.systemd_install()
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved2 is not None: _g['get_systemd_unit_path']=_saved2
            if _saved is None: _sys.modules.pop('hermes_cli.gateway_service_owner',None)
            else: _sys.modules['hermes_cli.gateway_service_owner']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
