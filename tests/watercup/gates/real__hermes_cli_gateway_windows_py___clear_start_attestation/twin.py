'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/gateway_windows.py'
    PY_FN='_clear_start_attestation'
    C_FN='cc483_clear_attestation_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _cap={'called':False}
        class _FakePath:
            def unlink(self,missing_ok=False):
                _cap['called']=True
                if fx.get('unlink_raises'): raise OSError('x')
        _o1=getattr(mod,'_start_attestation_path',None)
        if _o1 is not None: mod._start_attestation_path=lambda home=None: _FakePath()
        try:
            mod._clear_start_attestation()
            return f"{fx.get('path_str') or ''}|{_cap['called']}"
        finally:
            if _o1 is not None: mod._start_attestation_path=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
