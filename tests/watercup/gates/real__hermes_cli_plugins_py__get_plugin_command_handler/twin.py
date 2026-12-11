'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='get_plugin_command_handler'
    C_FN='cc837_get_plugin_command_handler_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.get_plugin_command_handler.__globals__
        _old=_g.get('_ensure_plugins_discovered'); _g['_ensure_plugins_discovered']=lambda: _types.SimpleNamespace(_plugin_commands={})
        try:
            _r=mod.get_plugin_command_handler('zzz')
            return 'None' if _r is None else str(_r)
        finally: _g['_ensure_plugins_discovered']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
