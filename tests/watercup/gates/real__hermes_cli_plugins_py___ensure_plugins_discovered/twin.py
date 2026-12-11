'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='_ensure_plugins_discovered'
    C_FN='cc490_ensure_discovered_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _cap={'force':None}
        class _Mgr:
            def discover_and_load(self,force=False):
                _cap['force']=force
                if fx.get('raises'): raise RuntimeError('x')
        _mgr=_Mgr()
        _o1=getattr(mod,'get_plugin_manager',None)
        if _o1 is not None: mod.get_plugin_manager=lambda: _mgr
        try:
            _r=mod._ensure_plugins_discovered(force=bool(fx.get('force')))
            return f"manager|force={_cap['force']}"
        except Exception:
            return 'raised:True'
        finally:
            if _o1 is not None: mod.get_plugin_manager=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
