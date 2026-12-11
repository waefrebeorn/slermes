'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='resolve_gateway_liveness'
    C_FN='cc558_resolve_liveness_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _lv=mod.resolve_gateway_liveness(pid_probe=lambda pid_path=None,cleanup_stale=True: fx.get('pid'))
        return f"{_lv.running}|{_lv.pid}"

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
