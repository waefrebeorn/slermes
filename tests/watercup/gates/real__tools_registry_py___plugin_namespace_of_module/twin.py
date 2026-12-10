'''twin for batch315:_plugin_namespace_of_module.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_plugin_namespace_of_module'
    C_FN = 'cc315_plugin_namespace_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import threading as _th
        class _Self(mod.ToolRegistry):
            pass
        _self = _Self.__new__(_Self)
        _self._plugin_module_scopes = list(fx.get('scopes') or [])
        _self._lock = _th.Lock()
        _r = _self._plugin_namespace_of_module(fx.get('module_namespace') or '')
        return str(_r) if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
