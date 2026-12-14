'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_fleet.py'
    PY_FN='_write_fleet_restart_pending_marker'
    C_FN='cc460_fleet_marker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import pathlib as _pl
        _o1=getattr(mod,'_fleet_restart_pending_marker_path',None)
        if _o1 is not None: mod._fleet_restart_pending_marker_path=lambda: _pl.Path('C:/marker.json')
        _m=__import__('hermes_cli.update_cmd',fromlist=['_m'])
        _o2=getattr(mod,'_pytest_owns_live_checkout',None)
        if _o2 is not None: mod._pytest_owns_live_checkout=lambda p: bool(fx.get('pytest_owns'))
        _ho=__import__('hermes_cli.update_host_obligation',fromlist=['arm_host_obligation'])
        _o3=getattr(_ho,'arm_host_obligation',None); _ho.arm_host_obligation=lambda *a,**kw: bool(fx.get('armed'))
        try:
            _rt=[] if fx.get('runtimes_empty') else None
            return str(mod._write_fleet_restart_pending_marker(expected_sha='',runtimes=_rt,owner=''))
        finally:
            if _o1 is not None: mod._fleet_restart_pending_marker_path=_o1
            if _o2 is not None: mod._pytest_owns_live_checkout=_o2
            if _o3 is not None: _ho.arm_host_obligation=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
