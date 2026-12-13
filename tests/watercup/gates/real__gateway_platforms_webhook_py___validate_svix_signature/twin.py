'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/platforms/webhook.py'
    PY_FN='_validate_svix_signature'
    C_FN='cc1674_validate_svix_signature_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, warnings as _w
        _w.filterwarnings('ignore')
        _self=_types.SimpleNamespace()
        try:
            _r=mod._validate_svix_signature(b'\x7fELF\x02\x01\x01', 'bash -c "echo hi"', 'bash -c "echo hi"', 'bash -c "echo hi"', 'bash -c "echo hi"')
            return str(_r)
        except BaseException as _e:
            return 'ERROR:'+type(_e).__name__

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
