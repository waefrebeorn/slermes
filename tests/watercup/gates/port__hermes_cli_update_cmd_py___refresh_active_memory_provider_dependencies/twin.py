'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/old_updater_deps.py'
    PY_FN='_refresh_active_memory_provider_dependencies'
    C_FN='cc794_refresh_active_memory_provider_dependencies_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod._refresh_active_memory_provider_dependencies.__globals__
        _old=_g.get('stop_historical_updater')
        _g['stop_historical_updater']=lambda *a,**k: None
        try:
            mod._refresh_active_memory_provider_dependencies()
            return 'done'
        finally: _g['stop_historical_updater']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
