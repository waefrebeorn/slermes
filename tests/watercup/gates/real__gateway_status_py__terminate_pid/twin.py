'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='gateway/status.py'
    PY_FN='terminate_pid'
    C_FN='cc561_terminate_pid_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        try:
            mod.terminate_pid(4242,force=bool(fx.get('force')))
            return 'done'
        except OSError:
            return 'raised:OSError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
