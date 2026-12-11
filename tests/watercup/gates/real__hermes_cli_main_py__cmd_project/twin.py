'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_project'
    C_FN='cc651_cmd_project_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.projects_cmd')
        def _fn(args): return str(fx.get('marker'))
        _fake.projects_command=_fn
        _saved=_sys.modules.get('hermes_cli.projects_cmd'); _sys.modules['hermes_cli.projects_cmd']=_fake
        try:
            _r=mod.cmd_project(_types.SimpleNamespace())
            return str(_r) if _r is not None else 'None'
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.projects_cmd',None)
            else: _sys.modules['hermes_cli.projects_cmd']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
