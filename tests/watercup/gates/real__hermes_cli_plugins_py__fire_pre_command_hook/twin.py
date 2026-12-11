'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/plugins.py'
    PY_FN='fire_pre_command_hook'
    C_FN='cc836_fire_pre_command_hook_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import types as _types
        _g=mod.fire_pre_command_hook.__globals__
        _old=_g.get('get_plugin_manager'); _g['get_plugin_manager']=lambda: _types.SimpleNamespace(has_hook=lambda h: False)
        try:
            mod.fire_pre_command_hook(surface='cli',command='help',alias_used='help',args_raw='')
            return 'done'
        finally: _g['get_plugin_manager']=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
