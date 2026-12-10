'''twin for batch316:plugin_scope_for_module.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = 'plugin_scope_for_module'
    C_FN = 'cc316_scope_for_module_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import threading as _th
        class _Self(mod.ToolRegistry):
            def current_scope_key(self):
                return fx.get('active') or ''
            def _plugin_namespace_of_module(self, module_namespace):
                return fx.get('owner')
        _self = _Self.__new__(_Self)
        _self._plugin_module_scopes = {k: set(v) for k, v in (fx.get('scopes_map') or {}).items()}
        _self._lock = _th.Lock()
        try:
            _r = _self.plugin_scope_for_module(fx.get('module_namespace') or '')
            return str(_r) if _r is not None else 'None'
        except Exception as e:
            return f"ERROR:{type(e).__name__}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
