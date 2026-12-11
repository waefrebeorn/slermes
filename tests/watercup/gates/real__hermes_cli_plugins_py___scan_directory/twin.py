'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_scan_directory'
    C_FN='cc835_scan_directory_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, pathlib as _pl
        _g=mod.PluginManager._scan_directory.__globals__
        _old=_g.get('scan_directory'); _g['scan_directory']=lambda *a,**k: []
        try:
            _r=mod.PluginManager._scan_directory(_types.SimpleNamespace(),_pl.Path('.'),'user')
            return str(_r)
        finally: _g['scan_directory']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
