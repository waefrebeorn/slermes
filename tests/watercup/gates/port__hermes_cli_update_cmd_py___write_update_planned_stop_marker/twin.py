'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/update_cmd_windows.py'
    PY_FN='_write_update_planned_stop_marker'
    C_FN='cc800_write_update_planned_stop_marker_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types, pathlib as _pl
        _fakes={}
        _gs=_types.ModuleType('gateway.status'); _gs._get_process_start_time=lambda pid: 0; _fakes['gateway.status']=_gs
        _ut=_types.ModuleType('utils'); _ut.atomic_json_write=lambda *a,**k: None; _fakes['utils']=_ut
        _olds={}
        for _k,_v in _fakes.items(): _olds[_k]=_sys.modules.get(_k); _sys.modules[_k]=_v
        for _k in _fakes:
            _parts=_k.split('.')
            _top=_sys.modules.get(_parts[0])
        import gateway as _gw; _oldgw=getattr(_gw,'status',None); _gw.status=_gs
        try:
            _r=mod._write_update_planned_stop_marker(_pl.Path('.'),123)
            return str(_r)
        finally:
            for _k in _olds:
                if _olds[_k] is None: _sys.modules.pop(_k,None)
                else: _sys.modules[_k]=_olds[_k]
            _gw.status=_oldgw

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
