'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_plugin_manager'
    C_FN='cc838_get_plugin_manager_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _sentinel=_types.SimpleNamespace()
        _g=mod.get_plugin_manager.__globals__
        _olds={}
        for _k,_v in [('_plugin_home_key',lambda: 'k-b838'),('_plugin_managers_by_home',{'k-b838': _sentinel}),('_plugin_manager',_sentinel),('_attach_published_gateway_host',lambda m: None),('_attach_published_tui_host',lambda m: None)]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            _r=mod.get_plugin_manager()
            return type(_r).__name__
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
