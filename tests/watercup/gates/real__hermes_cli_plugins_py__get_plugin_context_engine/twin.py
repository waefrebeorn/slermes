'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_plugin_context_engine'
    C_FN='cc462_context_engine_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _o1=getattr(mod,'_ensure_plugins_discovered',None)
        if _o1 is not None: mod._ensure_plugins_discovered=lambda: _types.SimpleNamespace(_context_engine=fx.get('engine'))
        try:
            _r=mod.get_plugin_context_engine(); return _r if isinstance(_r,str) else str(_r)
        finally:
            if _o1 is not None: mod._ensure_plugins_discovered=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
