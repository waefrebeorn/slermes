'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway.py'
    PY_FN='get_systemd_unit_path'
    C_FN='cc467_systemd_unit_path_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'get_service_name',None)
        if _o1 is not None: mod.get_service_name=lambda: fx.get('name') or ''
        _o2=getattr(mod,'_SYSTEM_UNIT_DIR',None); mod._SYSTEM_UNIT_DIR=_pl.Path(fx.get('sys_dir') or '')
        _o3=getattr(mod,'user_systemd_unit_dir',None)
        if _o3 is not None: mod.user_systemd_unit_dir=lambda: _pl.Path(fx.get('user_dir') or '')
        try: return str(mod.get_systemd_unit_path(bool(fx.get('system'))))
        finally:
            if _o1 is not None: mod.get_service_name=_o1
            if _o2 is not None: mod._SYSTEM_UNIT_DIR=_o2
            if _o3 is not None: mod.user_systemd_unit_dir=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
