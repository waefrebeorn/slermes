'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='_is_service_running'
    C_FN='cc467_is_service_running_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import subprocess as _sp, pathlib as _pl, types as _types
        _saved={}
        def _patch(name,val):
            _saved[name]=getattr(mod,name,None)
            if _saved[name] is not None: setattr(mod,name,val)
        _patch('supports_systemd_services',lambda: bool(fx.get('supports')))
        _patch('_systemd_unit_is_active',lambda system=False: bool(fx.get('sys_active')) if system else bool(fx.get('user_active')))
        _patch('is_macos',lambda: bool(fx.get('is_macos')))
        _patch('get_launchd_plist_path',lambda: _types.SimpleNamespace(exists=lambda: bool(fx.get('plist_exists'))))
        _patch('get_launchd_label',lambda: 'ai.hermes.gateway')
        def _reg(label,timeout=10):
            if fx.get('timeout_raises'): raise _sp.TimeoutExpired('launchctl',timeout)
            return bool(fx.get('launchd'))
        _patch('_launchd_service_registered',_reg)
        _patch('find_gateway_pids',lambda: list(range(int(fx.get('pids') or 0))))
        try: return str(mod._is_service_running())
        finally:
            for _n,_v in _saved.items():
                if _v is not None: setattr(mod,_n,_v)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
