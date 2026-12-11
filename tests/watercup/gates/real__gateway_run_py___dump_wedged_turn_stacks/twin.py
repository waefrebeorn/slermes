'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/run.py'
    PY_FN='_dump_wedged_turn_stacks'
    C_FN='cc1000_dump_wedged_turn_stacks_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _fn=getattr(mod.GatewayRunner,'_dump_wedged_turn_stacks',None) or mod._dump_wedged_turn_stacks
        _r=_fn('t1')
        return str(_r)

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
