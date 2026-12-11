'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_reset_plugin_managers_for_tests'
    C_FN='cc490_reset_managers_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cap={'n':0}
        class _Mgr:
            def unload(self):
                if fx.get('unload_raises'): raise RuntimeError('x')
        _mgrs=[_Mgr() for _ in range(int(fx.get('n') or 0))]
        _o_home=getattr(mod,'_plugin_managers_by_home',None)
        _o_pm=getattr(mod,'_plugin_manager',None)
        _o_clear=getattr(mod,'_clear_plugin_submodules',None)
        if _o_home is not None: mod._plugin_managers_by_home={f'h{i}': m for i,m in enumerate(_mgrs)}
        if _o_pm is not None: mod._plugin_manager=None
        if _o_clear is not None: mod._clear_plugin_submodules=lambda mgr: _cap.update(n=_cap['n']+1)
        _reg=__import__('hermes_cli.dashboard_auth.registry',fromlist=['clear_providers'])
        _o_cp=getattr(_reg,'clear_providers',None); _reg.clear_providers=lambda: None
        try:
            mod._reset_plugin_managers_for_tests()
            return f"{_cap['n']}|cleared"
        finally:
            if _o_home is not None: mod._plugin_managers_by_home=_o_home
            if _o_pm is not None: mod._plugin_manager=_o_pm
            if _o_clear is not None: mod._clear_plugin_submodules=_o_clear
            if _o_cp is not None: _reg.clear_providers=_o_cp

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
