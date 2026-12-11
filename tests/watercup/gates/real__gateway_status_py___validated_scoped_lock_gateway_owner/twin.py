'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='_validated_scoped_lock_gateway_owner'
    C_FN='cc545_validated_owner_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_record_looks_like_gateway',None)
        if _o1 is not None: mod._record_looks_like_gateway=lambda record: bool(fx.get('looks'))
        try:
            _r=mod._validated_scoped_lock_gateway_owner({})
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._record_looks_like_gateway=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
