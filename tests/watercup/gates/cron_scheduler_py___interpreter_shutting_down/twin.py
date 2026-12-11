'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cron/scheduler.py'
    PY_FN='_interpreter_shutting_down'
    C_FN='cc447_interpreter_shutting_down_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _is=__import__('agent.interpreter_shutdown',fromlist=['interpreter_shutting_down'])
        _o1=getattr(_is,'interpreter_shutting_down',None); _is.interpreter_shutting_down=lambda exc=None: bool(fx.get('result'))
        try: return str(mod._interpreter_shutting_down(None))
        finally:
            if _o1 is not None: _is.interpreter_shutting_down=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
