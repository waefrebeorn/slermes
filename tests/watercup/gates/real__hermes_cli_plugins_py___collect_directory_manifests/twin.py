'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_collect_directory_manifests'
    C_FN='cc833_collect_directory_manifests_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.PluginManager._collect_directory_manifests.__globals__
        _old=_g.get('collect_directory_manifests'); _g['collect_directory_manifests']=lambda home: []
        try:
            _r=mod.PluginManager._collect_directory_manifests(_types.SimpleNamespace(home_path='x'))
            return str(_r)
        finally: _g['collect_directory_manifests']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
