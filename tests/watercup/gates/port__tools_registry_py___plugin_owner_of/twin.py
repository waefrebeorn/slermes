'''twin for batch416:_plugin_owner_of.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_plugin_owner_of'
    C_FN = 'cc416_plugin_owner_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Sub(mod.ToolRegistry):
            def _callable_module(self, handler):
                return fx.get('module') or ''
            def _plugin_namespace_of_module(self, module_namespace):
                return fx.get('namespace')
        _self = _Sub.__new__(_Sub)
        _r = _self._plugin_owner_of(lambda: None)
        return _r if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
