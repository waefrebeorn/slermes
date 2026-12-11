'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='cli.py'
    PY_FN='_get_plugin_cmd_handler_names'
    C_FN='cc780_get_plugin_cmd_handler_names_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _key='hermes_cli.plugins'; _old=_sys.modules.get(_key)
        _fake=_types.ModuleType(_key); _fake.get_plugin_commands=lambda: {'a':1}
        _sys.modules[_key]=_fake
        try:
            return str(mod._get_plugin_cmd_handler_names())
        finally:
            if _old is None: _sys.modules.pop(_key,None)
            else: _sys.modules[_key]=_old

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
