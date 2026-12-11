'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_verify'
    C_FN='cc651_cmd_verify_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.verify_cmd')
        _fake.run_verify_command=lambda args: int(fx.get('code') or 0)
        _saved=_sys.modules.get('hermes_cli.verify_cmd'); _sys.modules['hermes_cli.verify_cmd']=_fake
        try:
            mod.cmd_verify(_types.SimpleNamespace()); return 'done'
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.verify_cmd',None)
            else: _sys.modules['hermes_cli.verify_cmd']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
