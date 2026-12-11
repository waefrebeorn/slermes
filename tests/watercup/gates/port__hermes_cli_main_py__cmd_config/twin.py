'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_config'
    C_FN='cc634_cmd_config_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.config')
        _fake.config_command=lambda args: None
        _saved=_sys.modules.get('hermes_cli.config'); _sys.modules['hermes_cli.config']=_fake
        try:
            mod.cmd_config(_types.SimpleNamespace())
            return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.config',None)
            else: _sys.modules['hermes_cli.config']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
