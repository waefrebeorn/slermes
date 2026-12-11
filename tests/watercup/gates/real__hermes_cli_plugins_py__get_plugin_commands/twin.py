'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_plugin_commands'
    C_FN='cc477_get_plugin_commands_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types, json as _j
        _o1=getattr(mod,'_ensure_plugins_discovered',None)
        if _o1 is not None: mod._ensure_plugins_discovered=lambda: _types.SimpleNamespace(_plugin_commands=fx.get('commands') or {})
        try: return _j.dumps(mod.get_plugin_commands(),sort_keys=True)
        finally:
            if _o1 is not None: mod._ensure_plugins_discovered=_o1

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
