'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='take_over_scoped_lock_holder'
    C_FN='cc563_take_over_holder_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _o1=getattr(mod,'_validated_scoped_lock_gateway_owner',None)
        if _o1 is not None: mod._validated_scoped_lock_gateway_owner=lambda record: None
        try:
            _r=mod.take_over_scoped_lock_holder({})
            return str(_r) if _r is not None else 'None'
        finally:
            if _o1 is not None: mod._validated_scoped_lock_gateway_owner=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
