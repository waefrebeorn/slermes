'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/old_updater_deps.py'
    PY_FN='_refresh_active_lazy_features'
    C_FN='cc568_refresh_lazy_features_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        try:
            mod._refresh_active_lazy_features()
            return 'done'
        except ImportError:
            return 'raised:ImportError'

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
