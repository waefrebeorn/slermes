'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_auth'
    C_FN='cc634_cmd_auth_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.auth_commands')
        _fake.auth_command=lambda args: str(fx.get('marker'))
        _saved=_sys.modules.get('hermes_cli.auth_commands'); _sys.modules['hermes_cli.auth_commands']=_fake
        try:
            mod.cmd_auth(_types.SimpleNamespace())
            return str(fx.get('marker'))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.auth_commands',None)
            else: _sys.modules['hermes_cli.auth_commands']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
