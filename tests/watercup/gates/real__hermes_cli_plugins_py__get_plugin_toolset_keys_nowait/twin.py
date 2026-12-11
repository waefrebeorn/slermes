'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_plugin_toolset_keys_nowait'
    C_FN='cc839_get_plugin_toolset_keys_nowait_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        _g=mod.get_plugin_toolset_keys_nowait.__globals__
        _old=_g.get('_nowait_plugin_set'); _g['_nowait_plugin_set']=lambda k,f: set()
        try:
            _r=mod.get_plugin_toolset_keys_nowait()
            return str(_r)
        finally: _g['_nowait_plugin_set']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
