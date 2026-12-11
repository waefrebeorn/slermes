'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_read_gateway_lock_record'
    C_FN='cc469_read_lock_record_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j, pathlib as _pl, copy as _cp
        _o1=getattr(mod,'_read_json_file',None)
        if _o1 is not None: mod._read_json_file=lambda p,bare_pid_ok=False: _cp.deepcopy(fx.get('record'))
        _o2=getattr(mod,'_get_gateway_lock_path',None)
        if _o2 is not None: mod._get_gateway_lock_path=lambda p=None: _pl.Path(fx.get('default_path') or '')
        _lp=_pl.Path(fx.get('lock_path')) if fx.get('lock_path') else None
        try: return _j.dumps(mod._read_gateway_lock_record(_lp),sort_keys=True)
        finally:
            if _o1 is not None: mod._read_json_file=_o1
            if _o2 is not None: mod._get_gateway_lock_path=_o2

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
