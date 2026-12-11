'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_discover_and_load_inner'
    C_FN='cc832_discover_and_load_inner_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _self=_types.SimpleNamespace(_collect_directory_manifests=lambda: [],_scan_entry_points=lambda: [])
        _g=mod.PluginManager._discover_and_load_inner.__globals__
        _olds={}
        for _k,_v in [('_get_disabled_plugins',lambda: set()),('_get_enabled_plugins',lambda: None),('legacy_relay_plugin_keys',lambda e: set())]:
            _olds[_k]=_g.get(_k); _g[_k]=_v
        try:
            mod.PluginManager._discover_and_load_inner(_self)
            return 'done'
        finally:
            for _k in _olds: _g[_k]=_olds[_k]

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
