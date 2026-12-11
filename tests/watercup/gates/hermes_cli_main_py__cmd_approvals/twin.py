'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_approvals'
    C_FN='cc632_cmd_approvals_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.approvals_suggest')
        _fake.approvals_command=lambda args: int(fx.get('status') or 0)
        _saved=_sys.modules.get('hermes_cli.approvals_suggest'); _sys.modules['hermes_cli.approvals_suggest']=_fake
        try:
            _r=mod.cmd_approvals(_types.SimpleNamespace())
            return str(_r)
        except SystemExit as _e:
            return f'exit:{_e.code}'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.approvals_suggest',None)
            else: _sys.modules['hermes_cli.approvals_suggest']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
