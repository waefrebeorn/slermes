'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_build_runtime_status_record'
    C_FN='cc469_build_runtime_record_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import json as _j, copy as _cp
        _o1=getattr(mod,'_build_pid_record',None)
        if _o1 is not None: mod._build_pid_record=lambda: _cp.deepcopy(fx.get('pid_record') or {})
        _o2=getattr(mod,'_get_code_identity_fields',None)
        if _o2 is not None: mod._get_code_identity_fields=lambda: _cp.deepcopy(fx.get('identity') or {})
        _o3=getattr(mod,'_utc_now_iso',None)
        if _o3 is not None: mod._utc_now_iso=lambda: fx.get('now_iso') or ''
        try: return _j.dumps(mod._build_runtime_status_record(),sort_keys=True)
        finally:
            if _o1 is not None: mod._build_pid_record=_o1
            if _o2 is not None: mod._get_code_identity_fields=_o2
            if _o3 is not None: mod._utc_now_iso=_o3

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
