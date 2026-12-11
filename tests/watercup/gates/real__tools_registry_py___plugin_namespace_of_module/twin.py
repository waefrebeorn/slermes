'''twin for batch416:_plugin_namespace_of_module.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_plugin_namespace_of_module'
    C_FN = 'cc416_namespace_of_module_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import threading as _th
        _self = mod.ToolRegistry.__new__(mod.ToolRegistry)
        _self._lock = _th.RLock()
        _self._plugin_module_scopes = set(fx.get('scopes') or [])
        _r = _self._plugin_namespace_of_module(fx.get('module_namespace') or '')
        return _r if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
