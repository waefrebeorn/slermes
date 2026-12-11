'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/observability/relay_shared_metrics.py'
    PY_FN='__init__'
    C_FN='cc952_init_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _old=mod.relay_runtime.get_runtime
        mod.relay_runtime.get_runtime=lambda: None
        try:
            _inst=mod._Runtime()
            return str(None)
        except RuntimeError as e:
            return 'raised:RuntimeError:'+str(e)
        finally:
            mod.relay_runtime.get_runtime=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
