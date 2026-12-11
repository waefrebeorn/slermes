'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_scan_entry_points'
    C_FN='cc833_scan_entry_points_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.PluginManager._scan_entry_points.__globals__
        _old=_g.get('discover_entrypoint_manifests'); _g['discover_entrypoint_manifests']=lambda: []
        try:
            _r=mod.PluginManager._scan_entry_points(_types.SimpleNamespace())
            return str(_r)
        finally: _g['discover_entrypoint_manifests']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
