'''twin for batch416:plugin_scope_for_callable.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'plugin_scope_for_callable'
    C_FN = 'cc416_plugin_scope_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        class _Sub(mod.ToolRegistry):
            def _callable_module(self, handler):
                return fx.get('module') or ''
            def plugin_scope_for_module(self, module_name):
                return fx.get('scope')
        _self = _Sub.__new__(_Sub)
        _r = _self.plugin_scope_for_callable(lambda: None)
        return _r if _r is not None else 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
