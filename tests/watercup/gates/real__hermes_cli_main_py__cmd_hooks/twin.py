'''twin'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE='hermes_cli/main.py'
    PY_FN='cmd_hooks'
    C_FN='cc650_cmd_hooks_json'

    def call(self,inp,inputs,idx=0):
        import json as _json
        fx=_json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod=self._mod
        import sys as _sys, types as _types
        _fake=_types.ModuleType('hermes_cli.hooks')
        def _fn(args): return str(fx.get('marker'))
        _fake.hooks_command=_fn
        _saved=_sys.modules.get('hermes_cli.hooks'); _sys.modules['hermes_cli.hooks']=_fake
        try:
            _r=mod.cmd_hooks(_types.SimpleNamespace())
            return str(fx.get('marker'))
        finally:
            if _saved is None: _sys.modules.pop('hermes_cli.hooks',None)
            else: _sys.modules['hermes_cli.hooks']=_saved

    def norm(self,c,result):
        c.valstr(result if isinstance(result,str) else str(result))


_t=_Twin()
trace=_t.trace
run=_t.run
